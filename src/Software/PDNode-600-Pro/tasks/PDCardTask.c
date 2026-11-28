/**
 * @file tasks/PDCardTask.c
 * @brief USB-C PDCard monitoring and control task.
 *
 * Polls 8 PDCard-4242 slots every 500 ms. Per slot:
 *   - MCP23017 GPIO reads/writes (PDC_DET, PD_ATTACH, PGOOD, PMIC_EN, PD_ENABLE)
 *   - TCA9548A channel select → MPQ4242 I2C reads (status, contract)
 *   - TCA9548A channel select → INA219 I2C read (output current)
 *   - CD74HC4067 analog mux → ADC for VBUS voltage (channels 8-15)
 *
 * MCP23017 GPIO signal layout (same on GPIOA and GPIOB):
 *   bit 0: PD_IRQ          (input,  NC on MPQ4242 — future PDCard use)
 *   bit 1: PMIC_EN         (output, active-LOW: 0 = allow PORT_EN through AND gate)
 *   bit 2: PD_ENABLE       (output, active-HIGH: 1 = enable PDCard power IC)
 *   bit 3: PDC_DET         (input,  NC — card detect broken on v1.0.0)
 *   bit 4: PD_ATTACH       (input,  open-drain from MPQ4242 GPIO1; needs pull-up)
 *   bit 5: PGOOD_COMBINED  (input,  push-pull from PDCard AND gate)
 *   bit 6: PD_RESET        (input,  NC on MPQ4242 — has external pull-up on card)
 *   bit 7: NC              (input,  reserved)
 *
 * Enable sequence: assert PD_ENABLE HIGH (power IC on), then PMIC_EN LOW (PORT_EN follows).
 * Disable sequence: PMIC_EN HIGH (block AND gate), then PD_ENABLE LOW.
 *
 * MCP23017 assignment:
 *   0x20 → ports 0 (GPIOA) and 1 (GPIOB)
 *   0x21 → ports 2 (GPIOA) and 3 (GPIOB)
 *   0x22 → ports 4 (GPIOA) and 5 (GPIOB)
 *   0x23 → ports 6 (GPIOA) and 7 (GPIOB)
 *
 * Card presence detection:
 *   PDC_DET hardware is not used (broken on v1.0.0). Instead, each slot is
 *   probed via TCA9548A every poll cycle using a non-destructive I2C read.
 *   Select the probe target with PDCARD_PROBE_IC in CONFIG.h:
 *     PDCARD_PROBE_INA219  (default) — reads INA219 CONFIG register
 *     PDCARD_PROBE_MPQ4242           — reads MPQ4242 MFR_ID register
 *
 * Hot-swap handling (driven by probe result):
 *   Card insertion: log, re-init MPQ4242 + INA219, apply desired_enable.
 *   Card removal:   log, deassert PMIC_EN/PD_ENABLE (MCP), clear telemetry.
 *
 * NOTE: PCB v1.0.0 has SDA/SCL swapped on MCP23017s 0x20-0x23.
 *       Set ENABLE_MCP23017_PORT_0123=0 to disable MCP until corrected.
 *       When disabled, VBUS threshold is used for attach detection.
 *
 * @project PDNode-600 Pro
 * @version 1.0.0
 */

#include "../CONFIG.h"
#include "PDCardTask.h"
#include "HealthTask.h"
#include "../drivers/TCA9548_driver.h"
#include "../drivers/MPQ4242_driver.h"
#include "../drivers/INA219_driver.h"
#include "../drivers/MCP23017_driver.h"

#define PDCARD_TAG      "[PDCARD]"
#define PDCARD_STACK    2048
#define PDCARD_POLL_MS  500

/* -------------------------------------------------------------------------- */
/*  Analog mux channel mapping                                                */
/* -------------------------------------------------------------------------- */

/* VBUS channels: CD74HC4067 channels 8-15 → ports 0-7 */
static const uint8_t k_vbus_mux_ch[PDCARD_NUM_PORTS] = {
    VBUS_VMON_PORT0, VBUS_VMON_PORT1, VBUS_VMON_PORT2, VBUS_VMON_PORT3,
    VBUS_VMON_PORT4, VBUS_VMON_PORT5, VBUS_VMON_PORT6, VBUS_VMON_PORT7
};

/* ADC scaling: 3.0 V reference, 12-bit.
 * VBUS: 90.9 kΩ + 10 kΩ voltage divider → × 11. */
#define ADC_VREF        3.0f
#define ADC_MAX         4095.0f
#define VBUS_DIVIDER    11.0f
#define VBUS_ATTACH_THR 1.0f    /* V — fallback attach threshold (no MCP) */

/* -------------------------------------------------------------------------- */
/*  MCP23017 GPIO constants                                                   */
/* -------------------------------------------------------------------------- */

/* Named bit positions for MCP23017 PDCard signals.
 * Identical layout on GPIOA (even port) and GPIOB (odd port).
 * Adding a new PDCard type: define its outputs here and update PDCARD_IODIR. */
#define PDCARD_BIT_PD_IRQ    0u  /* INPUT  — PDCard interrupt  (NC on MPQ4242)        */
#define PDCARD_BIT_PMIC_EN   1u  /* OUTPUT — 0=allow PORT_EN  (active-LOW AND gate)   */
#define PDCARD_BIT_PD_ENABLE 2u  /* OUTPUT — 1=enable PDCard IC (active-HIGH)         */
#define PDCARD_BIT_PDC_DET   3u  /* INPUT  — card detect      (NC, broken v1.0.0)     */
#define PDCARD_BIT_PD_ATTACH 4u  /* INPUT  — sink attach      (open-drain, pull-up)   */
#define PDCARD_BIT_PGOOD     5u  /* INPUT  — port power good  (push-pull AND gate)    */
#define PDCARD_BIT_PD_RESET  6u  /* INPUT  — PDCard reset     (NC on MPQ4242, ext PU) */
/* bit 7: NC — reserved */

/* IODIR: 0=output, 1=input. Outputs: PMIC_EN (1), PD_ENABLE (2). All others input. */
#define PDCARD_IODIR  ((uint8_t)(~((1u << PDCARD_BIT_PMIC_EN) | \
                                   (1u << PDCARD_BIT_PD_ENABLE)) & 0xFFu))  /* 0xF9 */

/* GPPU: hardware provides all necessary pull-ups — disable internal pull-ups. */
#define PDCARD_GPPU   0x00u

/* OLAT safe/disabled state: PMIC_EN=1 (blocks AND gate), PD_ENABLE=0 (IC off). */
#define PDCARD_OLAT_DISABLE ((uint8_t)(1u << PDCARD_BIT_PMIC_EN))  /* 0x02 */

/* IODIR HiZ state: all pins input — tri-states PD_ENABLE and PMIC_EN outputs. */
#define PDCARD_IODIR_HIZ    0xFFu

/* PDC_DET (bit 3) hardware is broken on v1.0.0 — not used.
 * Card presence is determined by I2C probe (PDCARD_PROBE_IC in CONFIG.h). */
#define PDCARD_GPIO_ATTACH(g)  (((g) >> PDCARD_BIT_PD_ATTACH) & 1u)  /* true = sink attach   */
#define PDCARD_GPIO_PGOOD(g)   (((g) >> PDCARD_BIT_PGOOD)     & 1u)  /* true = power good    */
#define PDCARD_GPIO_PD_EN(g)   (((g) >> PDCARD_BIT_PD_ENABLE) & 1u)  /* true = PDCard enabled*/

/* MCP23017 devices: 4 expanders × 2 ports each */
static mcp23017_t *s_mcp[4] = { NULL, NULL, NULL, NULL };
static const uint8_t k_mcp_addr[4] = {
    MCP23017_PORT_01, MCP23017_PORT_23,
    MCP23017_PORT_45, MCP23017_PORT_67
};

/* Pin numbers within the MCP23017 (0-7 = GPIOA, 8-15 = GPIOB).
 * Even ports use GPIOA (offset 0), odd ports use GPIOB (offset 8). */
static inline uint8_t pin_pmic_en(uint8_t port) { return (port & 1u) * 8u + PDCARD_BIT_PMIC_EN;   }
static inline uint8_t pin_pd_en  (uint8_t port) { return (port & 1u) * 8u + PDCARD_BIT_PD_ENABLE; }

/* -------------------------------------------------------------------------- */
/*  Task state                                                                */
/* -------------------------------------------------------------------------- */

static pdcard_telemetry_t  s_telem[PDCARD_NUM_PORTS];
static bool                s_desired_enabled[PDCARD_NUM_PORTS];
static uint32_t            s_attach_ts[PDCARD_NUM_PORTS];   /* epoch of last attach */
static uint8_t             s_pdo_sw[PDCARD_NUM_PORTS];      /* software PDO tracking */
static bool                s_card_prev[PDCARD_NUM_PORTS];   /* previous card-present state */
static SemaphoreHandle_t   s_mutex = NULL;
static volatile bool       s_ready = false;

/* -------------------------------------------------------------------------- */
/*  Analog mux + ADC helpers                                                  */
/* -------------------------------------------------------------------------- */

static void mux_select(uint8_t ch) {
    gpio_put(PIN_MUX_S0, (ch >> 0) & 1);
    gpio_put(PIN_MUX_S1, (ch >> 1) & 1);
    gpio_put(PIN_MUX_S2, (ch >> 2) & 1);
    gpio_put(PIN_MUX_S3, (ch >> 3) & 1);
    sleep_us(10);   /* RC settle */
}

static float adc_read_voltage(uint8_t mux_ch, float divider) {
    mux_select(mux_ch);
    adc_select_input(5);  /* ADC5 = PIN_MUX_OUTPUT (GPIO45) */
    (void)adc_read();     /* discard first sample (MUX settling) */
    uint32_t acc = 0;
    for (int i = 0; i < 8; i++) acc += adc_read();
    float v_adc = ((float)(acc / 8u)) * (ADC_VREF / ADC_MAX);
    return v_adc * divider;
}

/* -------------------------------------------------------------------------- */
/*  MCP23017 GPIO helpers                                                     */
/* -------------------------------------------------------------------------- */

static bool mcp_read_port_gpio(uint8_t port, uint8_t *out) {
    mcp23017_t *m = s_mcp[port >> 1];
    if (!m) { *out = 0; return false; }
    mcp23017_reg_t reg = (port & 1u) ? MCP23017_GPIOB : MCP23017_GPIOA;
    return mcp_read_reg(m, reg, out);
}

static void mcp_apply_port_enable(uint8_t port, bool en) {
    mcp23017_t *m = s_mcp[port >> 1];
    if (!m) return;
    if (en) {
        /* Enable: assert PD_ENABLE first (power IC on), then release PMIC_EN */
        mcp_write_pin(m, pin_pd_en(port),   1u);  /* PD_ENABLE HIGH = enable power IC  */
        mcp_write_pin(m, pin_pmic_en(port), 0u);  /* PMIC_EN LOW   = allow PORT_EN     */
    } else {
        /* Disable: block AND gate first, then deassert PD_ENABLE */
        mcp_write_pin(m, pin_pmic_en(port), 1u);  /* PMIC_EN HIGH  = block PORT_EN     */
        mcp_write_pin(m, pin_pd_en(port),   0u);  /* PD_ENABLE LOW = disable power IC  */
    }
}

/* -------------------------------------------------------------------------- */
/*  Contract string builder                                                   */
/* -------------------------------------------------------------------------- */

static void build_contract_str(char *buf, size_t sz,
                                float vbus_v, float cw,
                                uint8_t pdo_idx, bool pps) {
    if (pdo_idx == 0 || cw < 0.5f) {
        strncpy(buf, "No Contract", sz);
        buf[sz - 1] = '\0';
        return;
    }
    float amps = (vbus_v > 0.5f) ? (cw / vbus_v) : 0.0f;
    const char *prefix = pps ? "PPS " : "";
    snprintf(buf, sz, "%s%.1fV %.2fA (%.0fW)", prefix, vbus_v, amps, cw);
}

/* -------------------------------------------------------------------------- */
/*  Slot initialise / clear helpers                                           */
/* -------------------------------------------------------------------------- */

/* Init MPQ4242 + INA219 for one slot via TCA. Must be called outside mutex. */
static void init_slot(uint8_t port) {
    if (!TCA9548_SelectChannel(port)) return;
    MPQ4242_Init(MPQ4242_I2C_ADDR);
    INA219_Init(INA219_I2C_ADDR);
    TCA9548_DisableAll();
}

/* Reset telemetry to safe defaults on card removal. Must be called under mutex. */
static void clear_slot_locked(uint8_t port) {
    memset(&s_telem[port], 0, sizeof(s_telem[port]));
    strncpy(s_telem[port].contract, "No Contract", sizeof(s_telem[port].contract));
    s_pdo_sw[port]   = 0;
    s_attach_ts[port] = 0;
}

/* -------------------------------------------------------------------------- */
/*  Enable/disable a port (MCP GPIO + MPQ4242 EN bit)                        */
/* -------------------------------------------------------------------------- */

static void apply_enable(uint8_t port, bool en) {
#if ENABLE_MCP23017_PORT_0123
    mcp_apply_port_enable(port, en);
#endif
    if (TCA9548_SelectChannel(port)) {
        MPQ4242_SetEnable(MPQ4242_I2C_ADDR, en);
        TCA9548_DisableAll();
    }
}

/* -------------------------------------------------------------------------- */
/*  Poll sub-functions                                                        */
/* -------------------------------------------------------------------------- */

/* -------------------------------------------------------------------------- */
/*  I2C probe-based card presence detection                                  */
/* -------------------------------------------------------------------------- */

/* Probe one slot via TCA. TCA channel must be pre-selected. */
static bool probe_slot_selected(void) {
#if PDCARD_PROBE_IC == PDCARD_PROBE_MPQ4242
    return MPQ4242_Probe(MPQ4242_I2C_ADDR);
#else
    return INA219_Probe(INA219_I2C_ADDR);
#endif
}

static void poll_card_presence(void) {
    for (int p = 0; p < PDCARD_NUM_PORTS; p++) {
        if (!TCA9548_SelectChannel((uint8_t)p)) continue;
        bool present = probe_slot_selected();
        TCA9548_DisableAll();

        bool was_present = s_card_prev[p];
        s_card_prev[p] = present;

        if (!present && was_present) {
            /* ---- Card removed ---- */
            WARNING_PRINT("%s Port %d: card removed — cutting power\r\n",
                          PDCARD_TAG, p);
#if ENABLE_MCP23017_PORT_0123
            mcp_apply_port_enable((uint8_t)p, false);
#endif
            if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10))) {
                clear_slot_locked((uint8_t)p);
                s_desired_enabled[p] = false;
                xSemaphoreGive(s_mutex);
            }
            continue;
        }

        if (present && !was_present) {
            /* ---- Card inserted ---- */
            INFO_PRINT("%s Port %d: card detected — initialising\r\n",
                       PDCARD_TAG, p);
            init_slot((uint8_t)p);
            bool desired;
            if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10))) {
                desired = s_desired_enabled[p];
                xSemaphoreGive(s_mutex);
            } else {
                desired = false;
            }
            apply_enable((uint8_t)p, desired);
        }

        /* Update card_present every cycle */
        if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10))) {
            s_telem[p].card_present = present;
            xSemaphoreGive(s_mutex);
        }
    }
}

/* Read MCP GPIO signals (attach, pgood, enabled readback). Card presence is
 * handled by poll_card_presence() — not PDC_DET. */
static void poll_mcp_gpio(void) {
#if ENABLE_MCP23017_PORT_0123
    for (int p = 0; p < PDCARD_NUM_PORTS; p++) {
        if (!s_telem[p].card_present) continue;

        uint8_t gv = 0;
        if (!mcp_read_port_gpio((uint8_t)p, &gv)) continue;

        if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10))) {
            s_telem[p].pgood   = (bool)PDCARD_GPIO_PGOOD(gv);
            s_telem[p].enabled = (bool)PDCARD_GPIO_PD_EN(gv);
            /* PD_ATTACH from MPQ4242 GPIO1 output, authoritative when MCP works */
            s_telem[p].attached = (bool)PDCARD_GPIO_ATTACH(gv);
            xSemaphoreGive(s_mutex);
        }
    }
#endif
}

static void poll_analog_mux(void) {
    uint32_t now_s = to_ms_since_boot(get_absolute_time()) / 1000u;

    for (int p = 0; p < PDCARD_NUM_PORTS; p++) {
#if ENABLE_MCP23017_PORT_0123
        /* Skip VBUS reading if no card is seated */
        if (!s_telem[p].card_present) continue;
#endif
        float vbus = adc_read_voltage(k_vbus_mux_ch[p], VBUS_DIVIDER);

        if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10))) {
            s_telem[p].vbus_v = vbus;

#if !ENABLE_MCP23017_PORT_0123
            /* Fallback attach detection when MCP is unavailable */
            bool att = (vbus > VBUS_ATTACH_THR);
            if (att && !s_telem[p].attached)
                s_attach_ts[p] = now_s;
            if (!att) {
                s_attach_ts[p] = now_s;
                s_pdo_sw[p]    = 0;
            }
            s_telem[p].attached = att;
            s_telem[p].uptime_s = att ? (now_s - s_attach_ts[p]) : 0u;
#else
            /* Uptime maintained from PD_ATTACH edge (set in poll_mcp_gpio) */
            bool att = s_telem[p].attached;
            if (att && s_attach_ts[p] == 0)
                s_attach_ts[p] = now_s;
            if (!att) {
                s_attach_ts[p] = 0;
                s_pdo_sw[p]    = 0;
            }
            s_telem[p].uptime_s = att ? (now_s - s_attach_ts[p]) : 0u;
#endif
            xSemaphoreGive(s_mutex);
        }
    }
}

static void poll_mpq4242(void) {
    for (int p = 0; p < PDCARD_NUM_PORTS; p++) {
#if ENABLE_MCP23017_PORT_0123
        if (!s_telem[p].card_present) continue;
#endif
        if (!TCA9548_SelectChannel((uint8_t)p)) continue;

        mpq4242_status_t st;
        bool ok = MPQ4242_ReadStatus(MPQ4242_I2C_ADDR, &st);
        TCA9548_DisableAll();
        if (!ok) continue;

        if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10))) {
            s_telem[p].fault = st.fault;

            if (st.pdo_index > 0)
                s_pdo_sw[p] = st.pdo_index;
            if (!s_telem[p].attached)
                s_pdo_sw[p] = 0;

            uint8_t eff_pdo = s_pdo_sw[p];
            float   cw      = (eff_pdo > 0) ? st.contract_w : 0.0f;

            s_telem[p].pdo_index  = eff_pdo;
            s_telem[p].pdo_is_pps = st.pdo_is_pps;
            s_telem[p].contract_w = cw;
            s_telem[p].pd_active  = (eff_pdo > 0);

            build_contract_str(s_telem[p].contract, sizeof(s_telem[p].contract),
                               s_telem[p].vbus_v, cw, eff_pdo, st.pdo_is_pps);
            xSemaphoreGive(s_mutex);
        }
    }
}

static void poll_ina219(void) {
    for (int p = 0; p < PDCARD_NUM_PORTS; p++) {
#if ENABLE_MCP23017_PORT_0123
        if (!s_telem[p].card_present) continue;
#endif
        if (!TCA9548_SelectChannel((uint8_t)p)) continue;

        float current = 0.0f;
        bool ok = INA219_Read(INA219_I2C_ADDR, INA219_RSENSE_OHM,
                              NULL, &current);
        TCA9548_DisableAll();
        if (!ok) continue;

        if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10))) {
            s_telem[p].current_a = current;
            xSemaphoreGive(s_mutex);
        }
    }
}

static void process_enable_requests(void) {
    for (int p = 0; p < PDCARD_NUM_PORTS; p++) {
        bool desired, current_en, present;
        if (!xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10))) continue;
        desired    = s_desired_enabled[p];
        current_en = s_telem[p].enabled;
        present    = s_telem[p].card_present;
        xSemaphoreGive(s_mutex);

        /* Never enable a slot with no card (MCP available).
         * When MCP is disabled we have no card presence info — allow. */
#if ENABLE_MCP23017_PORT_0123
        if (!present && desired) {
            /* Silently cancel the request; card is absent */
            if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10))) {
                s_desired_enabled[p] = false;
                xSemaphoreGive(s_mutex);
            }
            continue;
        }
#else
        (void)present;
#endif

        if (desired == current_en) continue;

        apply_enable((uint8_t)p, desired);

        if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10))) {
            s_telem[p].enabled = desired;
            xSemaphoreGive(s_mutex);
        }
    }
}

/* -------------------------------------------------------------------------- */
/*  Task function                                                             */
/* -------------------------------------------------------------------------- */

static void PDCardTask_Function(void *arg) {
    (void)arg;
    INFO_PRINT("%s Task started\r\n", PDCARD_TAG);

    /* ---- Analog mux select pins ---- */
    gpio_init(PIN_MUX_S0); gpio_set_dir(PIN_MUX_S0, GPIO_OUT);
    gpio_init(PIN_MUX_S1); gpio_set_dir(PIN_MUX_S1, GPIO_OUT);
    gpio_init(PIN_MUX_S2); gpio_set_dir(PIN_MUX_S2, GPIO_OUT);
    gpio_init(PIN_MUX_S3); gpio_set_dir(PIN_MUX_S3, GPIO_OUT);
    adc_gpio_init(PIN_MUX_OUTPUT);

    /* ---- TCA9548A I2C mux (all channels disabled initially) ---- */
    if (TCA9548_Init()) {
        INFO_PRINT("%s TCA9548A initialised\r\n", PDCARD_TAG);
    } else {
        WARNING_PRINT("%s TCA9548A init failed — MPQ4242/INA219 comms unavailable\r\n",
                      PDCARD_TAG);
    }

    /* ---- MCP23017 GPIO expanders ---- */
#if ENABLE_MCP23017_PORT_0123
    for (int i = 0; i < 4; i++) {
        s_mcp[i] = mcp_register(MCP23017_I2C_INSTANCE, k_mcp_addr[i],
                                 PIN_MCP23017_RST);
        if (!s_mcp[i]) {
            WARNING_PRINT("%s MCP23017 @ 0x%02X registration failed\r\n",
                          PDCARD_TAG, k_mcp_addr[i]);
            continue;
        }
        mcp_init(s_mcp[i]);
        /* Safe OLAT values BEFORE enabling outputs: PMIC off, PD_EN deasserted,
         * PD_RESET low. Must precede IODIR to avoid driving input pins (PGOOD,
         * PD_ATTACH, PD_IRQ) low against active external drivers. */
        mcp_write_reg(s_mcp[i], MCP23017_OLATA, PDCARD_OLAT_DISABLE);
        mcp_write_reg(s_mcp[i], MCP23017_OLATB, PDCARD_OLAT_DISABLE);
#if PDCARD_MCP_FORCE_HIZ
        /* HiZ mode: leave all pins as inputs — outputs remain tri-stated */
        mcp_write_reg(s_mcp[i], MCP23017_IODIRA, PDCARD_IODIR_HIZ);
        mcp_write_reg(s_mcp[i], MCP23017_IODIRB, PDCARD_IODIR_HIZ);
#else
        mcp_write_reg(s_mcp[i], MCP23017_IODIRA, PDCARD_IODIR);
        mcp_write_reg(s_mcp[i], MCP23017_IODIRB, PDCARD_IODIR);
#endif
        mcp_write_reg(s_mcp[i], MCP23017_GPPUA,  PDCARD_GPPU);
        mcp_write_reg(s_mcp[i], MCP23017_GPPUB,  PDCARD_GPPU);
        INFO_PRINT("%s MCP23017 @ 0x%02X initialised\r\n",
                   PDCARD_TAG, k_mcp_addr[i]);
    }
#else
    WARNING_PRINT("%s MCP23017 GPIO disabled (ENABLE_MCP23017_PORT_0123=0) — "
                  "no hot-swap detection\r\n", PDCARD_TAG);
#endif

    /* ---- Telemetry + state defaults ---- */
    for (int p = 0; p < PDCARD_NUM_PORTS; p++) {
        memset(&s_telem[p], 0, sizeof(s_telem[p]));
        strncpy(s_telem[p].contract, "No Contract", sizeof(s_telem[p].contract));
        s_desired_enabled[p] = false;
        s_pdo_sw[p]          = 0;
        s_attach_ts[p]       = 0;
        s_card_prev[p]       = false;   /* assume absent; probe sets true */
    }

    /* ---- Startup probe: detect seated cards and initialise them ---- */
    INFO_PRINT("%s Probing slots (via %s)...\r\n", PDCARD_TAG,
               (PDCARD_PROBE_IC == PDCARD_PROBE_MPQ4242) ? "MPQ4242" : "INA219");
    for (int p = 0; p < PDCARD_NUM_PORTS; p++) {
        if (!TCA9548_SelectChannel((uint8_t)p)) continue;
        bool present = probe_slot_selected();
        TCA9548_DisableAll();
        s_card_prev[p]            = present;
        s_telem[p].card_present   = present;
        if (present) {
            INFO_PRINT("%s Port %d: card detected — initialising\r\n",
                       PDCARD_TAG, p);
            init_slot((uint8_t)p);
        }
    }

    s_ready = true;
    INFO_PRINT("%s Ready\r\n", PDCARD_TAG);

    /* ---- Main poll loop ---- */
    for (;;) {
        Health_Heartbeat(HEALTH_ID_PDCARD);
        poll_card_presence();       /* I2C probe → card_present; hot-swap edges  */
        poll_mcp_gpio();            /* attach/pgood/enabled readback (no PDC_DET)*/
        process_enable_requests();  /* gated on card_present                     */
        poll_analog_mux();          /* VBUS voltage; fallback attach when no MCP */
        poll_mpq4242();             /* PD contract status                        */
        poll_ina219();              /* output current                            */
        vTaskDelay(pdMS_TO_TICKS(PDCARD_POLL_MS));
    }
}

/* -------------------------------------------------------------------------- */
/*  Public API                                                                */
/* -------------------------------------------------------------------------- */

BaseType_t PDCardTask_Init(bool enable) {
    if (!enable) return pdPASS;
    s_mutex = xSemaphoreCreateMutex();
    if (!s_mutex) return pdFAIL;
    return xTaskCreate(PDCardTask_Function, "PDCard", PDCARD_STACK,
                       NULL, PDCARDTASK_PRIORITY, NULL);
}

bool PDCard_IsReady(void) { return s_ready; }

bool PDCard_GetTelemetry(uint8_t port, pdcard_telemetry_t *out) {
    if (port >= PDCARD_NUM_PORTS || !out || !s_ready) return false;
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10))) {
        *out = s_telem[port];
        xSemaphoreGive(s_mutex);
        return true;
    }
    return false;
}

bool PDCard_SetEnable(uint8_t port, bool on) {
    if (port >= PDCARD_NUM_PORTS || !s_ready) return false;
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10))) {
        s_desired_enabled[port] = on;
        xSemaphoreGive(s_mutex);
        return true;
    }
    return false;
}

