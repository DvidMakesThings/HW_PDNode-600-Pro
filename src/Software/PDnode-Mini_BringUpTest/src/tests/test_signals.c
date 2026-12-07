/** Extended analog, mux, power-switch and digital signal diagnostics. */
#include "tests.h"
#include "CONFIG.h"
#include "board.h"
#include "i2c_bus.h"
#include "usb_cdc.h"

static hal_adc_handle_t s_adc;
static bool s_adc_ready;
static uint32_t s_adc_vdda_mv = CFG_ADC_VREF_MV;
volatile uint32_t g_signal_adc_mv[5]; /* ref, input current, management VBUS, PDB, CAN current */
volatile uint32_t g_usb_diag_configured, g_usb_diag_dtr, g_usb_diag_crs;
volatile uint32_t g_usb_echo_count;

static bool within(uint32_t value, uint32_t expected, uint32_t tolerance)
{
  return value + tolerance >= expected && value <= expected + tolerance;
}

static bool adc_init(void)
{
  if (s_adc_ready) return true;
  HAL_RCC_ADC3_DisableClock();
  if (HAL_RCC_ADCDAC_SetConfigKernelClk(HAL_RCC_ADCDAC_CLK_SRC_HCLK, CFG_ADC_CLOCK_PRESCALER) != HAL_OK) return false;
  HAL_RCC_ADC3_EnableClock();
  hal_gpio_config_t gpio = {0};
  gpio.mode = HAL_GPIO_MODE_ANALOG;
  gpio.pull = HAL_GPIO_PULL_NO;
  if (HAL_GPIO_Init(CFG_ADC_PORT, CFG_ADC_VREF_IN_PIN | CFG_ADC_CURR_IN_PIN | CFG_ADC_VBUS_MGMT_PIN |
                    CFG_ADC_PDB_PIN | CFG_ADC_CURR_CAN_PIN, &gpio) != HAL_OK) return false;
  if (HAL_ADC_Init(&s_adc, HAL_ADC3) != HAL_OK) return false;
  hal_adc_config_t adc = {0};
  adc.resolution = HAL_ADC_RESOLUTION_12_BIT;
  adc.sampling_mode = HAL_ADC_SAMPLING_MODE_NORMAL;
  if (HAL_ADC_SetConfig(&s_adc, &adc) != HAL_OK) return false;
  hal_adc_reg_config_t reg = {0};
  reg.trigger_src = HAL_ADC_REG_TRIG_SOFTWARE;
  reg.sequencer_length = 1U;
  reg.sequencer_discont = HAL_ADC_REG_SEQ_DISCONT_DISABLE;
  reg.continuous = HAL_ADC_REG_CONV_SINGLE;
  reg.overrun = HAL_ADC_REG_OVR_DATA_OVERWRITTEN;
  if (HAL_ADC_REG_SetConfig(&s_adc, &reg) != HAL_OK) return false;
  hal_adc_channel_config_t ch = {0};
  ch.group = HAL_ADC_GROUP_REGULAR;
  ch.sequencer_rank = 1U;
  ch.sampling_time = HAL_ADC_SAMPLING_TIME_289CYCLES;
  ch.input_mode = HAL_ADC_IN_SINGLE_ENDED;
  if (HAL_ADC_SetConfigChannel(&s_adc, CFG_ADC_VREF_IN_CHANNEL, &ch) != HAL_OK ||
      HAL_ADC_Start(&s_adc) != HAL_OK || HAL_ADC_Calibrate(&s_adc) != HAL_OK) return false;
  if (HAL_ADC_Stop(&s_adc) != HAL_OK) return false;
  s_adc_ready = true;
  return true;
}

static bool adc_read(hal_adc_channel_t channel, const char *name, uint32_t *mv)
{
  if (!adc_init()) return false;
  hal_adc_channel_config_t ch = {0};
  ch.group = HAL_ADC_GROUP_REGULAR;
  ch.sequencer_rank = 1U;
  ch.sampling_time = HAL_ADC_SAMPLING_TIME_289CYCLES;
  ch.input_mode = HAL_ADC_IN_SINGLE_ENDED;
  /* HAL_ADC_Stop enters deep power-down, which loses analog calibration. */
  if (HAL_ADC_SetConfigChannel(&s_adc, channel, &ch) != HAL_OK || HAL_ADC_Start(&s_adc) != HAL_OK ||
      HAL_ADC_Calibrate(&s_adc) != HAL_OK) return false;
  uint32_t total = 0U, low = 4095U, high = 0U;
  bool ok = true;
  for (unsigned i = 0U; i <= CFG_ADC_SAMPLES; i++)
  {
    if (HAL_ADC_REG_StartConv(&s_adc) != HAL_OK || HAL_ADC_REG_PollForConv(&s_adc, CFG_ADC_TIMEOUT_MS) != HAL_OK)
    { ok = false; break; }
    uint32_t raw = (uint32_t)HAL_ADC_REG_ReadConversionData(&s_adc);
    if (HAL_ADC_REG_StopConv(&s_adc) != HAL_OK) { ok = false; break; }
    if (i == 0U) continue; /* discard the first sample after changing the mux */
    total += raw;
    if (raw < low) low = raw;
    if (raw > high) high = raw;
  }
  (void)HAL_ADC_REG_StopConv(&s_adc);
  (void)HAL_ADC_Stop(&s_adc);
  if (!ok) { report_printf(REPORT_INDENT "%s ADC conversion failed\r\n", name); return false; }
  uint32_t raw = (total + CFG_ADC_SAMPLES / 2U) / CFG_ADC_SAMPLES;
  *mv = (raw * s_adc_vdda_mv + 2047U) / 4095U;
  report_printf(REPORT_INDENT "%s: raw=%lu [%lu..%lu] -> %lu mV (VREF+=%lumV)\r\n",
                name, raw, low, high, *mv, s_adc_vdda_mv);
  return true;
}

static bool adc_measure_vdda(void)
{
  /* VREFINT exists on ADC1, while the external board signals use ADC3. */
  hal_adc_handle_t ref_adc = {0};
  HAL_RCC_ADC12_EnableClock();
  hal_adc_config_t adc = {0};
  adc.resolution = HAL_ADC_RESOLUTION_12_BIT;
  adc.sampling_mode = HAL_ADC_SAMPLING_MODE_NORMAL;
  hal_adc_reg_config_t reg = {0};
  reg.trigger_src = HAL_ADC_REG_TRIG_SOFTWARE;
  reg.sequencer_length = 1U;
  reg.sequencer_discont = HAL_ADC_REG_SEQ_DISCONT_DISABLE;
  reg.continuous = HAL_ADC_REG_CONV_SINGLE;
  reg.overrun = HAL_ADC_REG_OVR_DATA_OVERWRITTEN;
  hal_adc_channel_config_t ch = {0};
  ch.group = HAL_ADC_GROUP_REGULAR;
  ch.sequencer_rank = 1U;
  ch.sampling_time = HAL_ADC_SAMPLING_TIME_289CYCLES;
  ch.input_mode = HAL_ADC_IN_SINGLE_ENDED;
  if(HAL_ADC_Init(&ref_adc,HAL_ADC1)!=HAL_OK || HAL_ADC_SetConfig(&ref_adc,&adc)!=HAL_OK ||
     HAL_ADC_REG_SetConfig(&ref_adc,&reg)!=HAL_OK ||
     HAL_ADC_SetConfigChannel(&ref_adc,HAL_ADC_CHANNEL_VREFINT,&ch)!=HAL_OK ||
     HAL_ADC_Start(&ref_adc)!=HAL_OK || HAL_ADC_Calibrate(&ref_adc)!=HAL_OK) return false;
  HAL_Delay(1U);
  uint32_t sum=0U;
  bool ok=true;
  for(unsigned i=0;i<CFG_ADC_SAMPLES+1U;i++)
  {
    if(HAL_ADC_REG_StartConv(&ref_adc)!=HAL_OK || HAL_ADC_REG_PollForConv(&ref_adc,CFG_ADC_TIMEOUT_MS)!=HAL_OK)
    {ok=false;break;}
    uint32_t raw=(uint32_t)HAL_ADC_REG_ReadConversionData(&ref_adc);
    if(i)sum+=raw;
    if(HAL_ADC_REG_StopConv(&ref_adc)!=HAL_OK){ok=false;break;}
  }
  (void)HAL_ADC_Stop(&ref_adc);
  (void)HAL_ADC_DeInit(&ref_adc);
  uint32_t raw=(sum+CFG_ADC_SAMPLES/2U)/CFG_ADC_SAMPLES;
  uint32_t cal=*(volatile const uint32_t *)CFG_ADC_VREFINT_CAL_ADDRESS & 0xFFFFU;
  uint32_t vdda=raw?cal*CFG_ADC_VREFINT_CAL_MV/raw:0U;
  ok=ok && cal>0U && cal<4096U && vdda>=2700U && vdda<=3600U;
  report_printf(REPORT_INDENT "ADC1 VREFINT raw=%lu factory=%lu -> VREF+=%lumV %s\r\n",raw,cal,vdda,ok?"OK":"INVALID");
  if(ok && CFG_ADC_USE_FACTORY_VREFINT)s_adc_vdda_mv=vdda;
  report_printf(REPORT_INDENT "Scaling source=%s; configured measured rail=%umV. Factory discrepancy is diagnostic only when disabled.\r\n",
                CFG_ADC_USE_FACTORY_VREFINT?"factory VREFINT":"external TP1305 measurement",CFG_ADC_VREF_MV);
  return ok;
}

test_status_t test_analog(char *detail, size_t len)
{
  uint32_t ref=0, input=0, mgmt=0, off=0, on=0;
  if (!adc_init()) { fmt_snprintf(detail,len,"ADC3 init/calibration failed"); return TEST_FAIL; }
  s_adc_vdda_mv=CFG_ADC_VREF_MV;
  bool vdda_ok=adc_measure_vdda();
  report_printf(REPORT_INDENT "ADC3 kernel=%luHz, 12bit, 289-cycle sampling, %u averaged samples\r\n",
                HAL_ADC_GetClockFreq(&s_adc),CFG_ADC_SAMPLES);
  bool ok = adc_read(CFG_ADC_VREF_IN_CHANNEL,"ADC_VREF_IN PE8",&ref);
  ok = adc_read(CFG_ADC_CURR_IN_CHANNEL,"ADC_CURR_IN PE9",&input) && ok;
  ok = adc_read(CFG_ADC_VBUS_MGMT_CHANNEL,"ADC_VBUS_MGMT PE13",&mgmt) && ok;
  board_gpio_output(CFG_CAN_POWER_PORT,CFG_CAN_POWER_PIN,CFG_CAN_POWER_ACTIVE_LEVEL ^ 1U);
  HAL_Delay(CFG_CAN_POWER_SETTLE_MS);
  ok = adc_read(CFG_ADC_CURR_CAN_CHANNEL,"ADC_CURR_CAN power OFF",&off) && ok;
  board_gpio_write(CFG_CAN_POWER_PORT,CFG_CAN_POWER_PIN,CFG_CAN_POWER_ACTIVE_LEVEL);
  HAL_Delay(CFG_CAN_POWER_SETTLE_MS);
  ok = adc_read(CFG_ADC_CURR_CAN_CHANNEL,"ADC_CURR_CAN power ON",&on) && ok;
  g_signal_adc_mv[0]=ref;g_signal_adc_mv[1]=input;g_signal_adc_mv[2]=mgmt;g_signal_adc_mv[4]=on;
  int32_t input_ma = (int32_t)(((int64_t)input-(int64_t)ref)*1000000 / (CFG_CURRENT_SENSE_GAIN*CFG_INPUT_SHUNT_UOHM));
  int32_t can_ma = (int32_t)(((int64_t)on-(int64_t)ref)*1000000 / (CFG_CURRENT_SENSE_GAIN*CFG_CAN_SHUNT_UOHM));
  report_printf(REPORT_INDENT "INA190A1 estimates: input=%ldmA, CAN=%ldmA (offset from measured PE8)\r\n",input_ma,can_ma);
  bool ref_ok=within(ref,CFG_ADC_REF_EXPECTED_MV,CFG_ADC_REF_TOLERANCE_MV);
  bool mgmt_ok=within(mgmt,CFG_ADC_MGMT_EXPECTED_MV,CFG_ADC_MGMT_TOLERANCE_MV);
  bool can_ok=within(on,ref,CFG_CAN_IDLE_OFFSET_TOL_MV);
  report_printf(REPORT_INDENT "V_CAN_ENABLE PD13=1 left ON; zero-load offset check=%s\r\n",can_ok?"OK":"FAIL");
  fmt_snprintf(detail,len,"REF=%lumV %s; MGMT=%lumV %s; CAN=%lumV %s",ref,ref_ok?"OK":"FAIL",
               mgmt,mgmt_ok?"OK":"FAIL",on,can_ok?"OK":"FAIL");
  return (!CFG_ADC_USE_FACTORY_VREFINT || vdda_ok) && ok && ref_ok && mgmt_ok && can_ok ? TEST_PASS:TEST_FAIL;
}

static bool mcp_read(uint8_t reg,uint8_t *v) { return i2c_read_reg8(I2C_BUS_LOCAL,CFG_MCP23017_I2C_ADDR,reg,v,1U)==HAL_OK; }
static bool mcp_write(uint8_t reg,uint8_t v) { return i2c_write_reg8(I2C_BUS_LOCAL,CFG_MCP23017_I2C_ADDR,reg,&v,1U)==HAL_OK; }

test_status_t test_pdb_mux(char *detail,size_t len)
{
  uint8_t dir=0,latch=0;
  if (!adc_init() || !mcp_read(CFG_MCP_REG_IODIRA,&dir) || !mcp_read(CFG_MCP_REG_OLATA,&latch))
  { fmt_snprintf(detail,len,"ADC or MCP setup failed"); return TEST_FAIL; }
  bool ok=mcp_write(CFG_MCP_REG_OLATA,latch|CFG_PDB_MUX_DISABLE_MASK) &&
          mcp_write(CFG_MCP_REG_IODIRA,dir & (uint8_t)~CFG_PDB_MUX_CONTROL_MASK);
  static const uint8_t channels[]=CFG_PDB_MUX_PORT_CHANNELS;
  uint32_t voltages[5]={0};
  for(unsigned i=0;i<5 && ok;i++)
  {
    uint8_t c=i<4?channels[i]:CFG_PDB_MUX_VIN_CHANNEL;
    uint8_t select=(uint8_t)(((c&1U)<<7)|((c&2U)<<5)|((c&4U)<<3)|((c&8U)<<1));
    select |= latch & (uint8_t)~CFG_PDB_MUX_CONTROL_MASK;
    uint8_t pins=0,rd_dir=0;
    ok=mcp_write(CFG_MCP_REG_OLATA,select|CFG_PDB_MUX_DISABLE_MASK) &&
       mcp_write(CFG_MCP_REG_OLATA,select) && mcp_read(CFG_MCP_REG_GPIOA,&pins) &&
       mcp_read(CFG_MCP_REG_IODIRA,&rd_dir) && (rd_dir&CFG_PDB_MUX_CONTROL_MASK)==0 &&
       (pins&CFG_PDB_MUX_CONTROL_MASK)==(select&CFG_PDB_MUX_CONTROL_MASK);
    HAL_Delay(CFG_PDB_MUX_SETTLE_MS);
    report_printf(REPORT_INDENT "CD74HC4067 I%u %s%u: GPA=%02X select=%s\r\n",c,i<4?"port":"VIN",i<4?i+1:0,pins,ok?"OK":"FAIL");
    uint32_t mv=0;
    ok=adc_read(CFG_ADC_PDB_CHANNEL,"PDB_ADC PE14",&mv)&&ok;
    voltages[i]=mv*CFG_PDB_MUX_DIVIDER;
    report_printf(REPORT_INDENT "Scaled source=%lumV, divider=%u:1\r\n",voltages[i],CFG_PDB_MUX_DIVIDER);
    g_signal_adc_mv[3]=mv;
  }
  bool restored=mcp_write(CFG_MCP_REG_OLATA,latch|CFG_PDB_MUX_DISABLE_MASK);
  restored=mcp_write(CFG_MCP_REG_IODIRA,dir)&&restored;
  restored=mcp_write(CFG_MCP_REG_OLATA,latch)&&restored;
  uint8_t a,b;
  restored=mcp_read(CFG_MCP_REG_IODIRA,&a)&&mcp_read(CFG_MCP_REG_OLATA,&b)&&a==dir&&b==latch&&restored;
  report_printf(REPORT_INDENT "MCP port A restored=%s (IODIR=%02X OLAT=%02X); PD enables preserved\r\n",restored?"OK":"FAIL",dir,latch);
  fmt_snprintf(detail,len,"VBUS mV P1=%lu P2=%lu P3=%lu P4=%lu; VIN=%lu",voltages[0],voltages[1],voltages[2],voltages[3],voltages[4]);
  return ok&&restored&&voltages[4]>20000U&&voltages[4]<28000U?TEST_PASS:TEST_FAIL;
}

/* Explicit debugger-triggered, bounded Port1 converter test. Never runs at boot.
 * Save/restore muxes and EN_VBUS in firmware, even if the host disconnects.
 * No OTP, current-limit, protection, HS_G, or voltage-setting writes. */
volatile uint32_t g_pd_power_request, g_pd_power_sequence, g_pd_power_result;
volatile uint32_t g_pd_power_before_mv, g_pd_power_after_mv, g_pd_power_count;
volatile uint32_t g_pd_power_restore, g_pd_power_pwr_before, g_pd_power_pwr_after;
volatile uint32_t g_pd_power_mv[CFG_PD_POWER_TEST_SAMPLES];
volatile uint32_t g_pd_power_status[CFG_PD_POWER_TEST_SAMPLES];
volatile uint32_t g_pd_power_write_status, g_pd_power_read_status, g_pd_power_forced_readback;

static bool pd_read(uint8_t reg,uint8_t *v)
{ return i2c_read_reg8(I2C_BUS_LOCAL,CFG_PD_I2C_ADDR,reg,v,1U)==HAL_OK; }
static bool pd_write_checked(uint8_t reg,uint8_t v)
{
  uint8_t check=0;
  return i2c_write_reg8(I2C_BUS_LOCAL,CFG_PD_I2C_ADDR,reg,&v,1U)==HAL_OK && pd_read(reg,&check) && check==v;
}

void test_pd_power_poll(void)
{
  if (!g_pd_power_request) return;
  uint8_t mux=0,dir=0,latch=0,pwr=0,check=0;
  uint8_t en=0,lo=0,hi=0,ctl=0,def=0,status=0,id=0;
  bool saved=false,power_touched=false,mcp_touched=false,clock_touched=false;
  g_pd_power_result=2U; g_pd_power_restore=0U; g_pd_power_count=0U;
  g_pd_power_before_mv=0;g_pd_power_after_mv=0;
  for(unsigned i=0;i<CFG_PD_POWER_TEST_SAMPLES;i++){g_pd_power_mv[i]=0;g_pd_power_status[i]=0;}
  if(g_pd_power_request!=1U || !adc_init()) goto done;
  saved=i2c_read_byte(I2C_BUS_LOCAL,CFG_TCA9548A_I2C_ADDR,&mux)==HAL_OK &&
        mcp_read(CFG_MCP_REG_IODIRA,&dir) && mcp_read(CFG_MCP_REG_OLATA,&latch);
  if(!saved) goto done;
  if(i2c_write_byte(I2C_BUS_LOCAL,CFG_TCA9548A_I2C_ADDR,1U)!=HAL_OK ||
     i2c_read_byte(I2C_BUS_LOCAL,CFG_TCA9548A_I2C_ADDR,&check)!=HAL_OK || check!=1U) goto restore;
  if(!pd_read(0x37,&id)||id!=9U||!pd_read(0x38,&id)||id!=0x58U||
     !pd_read(0x18,&en)||!pd_read(CFG_PD_REG_PWR_CTL2,&pwr)||!pd_read(0x1A,&lo)||!pd_read(0x1B,&hi)||
     !pd_read(0x1F,&ctl)||!pd_read(0x2E,&def)||!pd_read(0x30,&status)) goto restore;
  g_pd_power_pwr_before=pwr;
  /* Refuse attached/faulted devices or anything other than default 5V control. */
  if(!(en&0x80U)||(pwr&0x80U)||(ctl&2U)||lo!=2U||hi!=0x1FU||(status&0xDBU)) goto restore;
  report_printf("PD Port1 one-shot EN_VBUS: default=%umV, SW1 TP810 is NOT VOUT\r\n",5000U+(def&3U)*50U);
  static const uint8_t channels[]=CFG_PDB_MUX_PORT_CHANNELS;
  uint8_t c=channels[0];
  uint8_t sel=(uint8_t)(((c&1U)<<7)|((c&2U)<<5)|((c&4U)<<3)|((c&8U)<<1));
  sel|=latch & (uint8_t)~CFG_PDB_MUX_CONTROL_MASK;
  mcp_touched=true;
  if(!mcp_write(CFG_MCP_REG_OLATA,sel|CFG_PDB_MUX_DISABLE_MASK)||
     !mcp_write(CFG_MCP_REG_IODIRA,dir & (uint8_t)~CFG_PDB_MUX_CONTROL_MASK)||
     !mcp_write(CFG_MCP_REG_OLATA,sel)||!mcp_read(CFG_MCP_REG_GPIOA,&check)||
     (check&CFG_PDB_MUX_CONTROL_MASK)!=(sel&CFG_PDB_MUX_CONTROL_MASK)) goto restore;
  HAL_Delay(CFG_PDB_MUX_SETTLE_MS);
  uint32_t mv=0;
  if(!adc_read(CFG_ADC_PDB_CHANNEL,"PD power BEFORE",&mv)) goto restore;
  g_pd_power_before_mv=mv*CFG_PDB_MUX_DIVIDER;
  if(g_pd_power_before_mv>1000U) goto restore;
  /* Datasheet p52: reads work while asleep, register writes require CLK_ON. */
  uint8_t wake=1U;
  clock_touched=true;
  if(i2c_write_reg8(I2C_BUS_LOCAL,CFG_PD_I2C_ADDR,CFG_PD_REG_CLK_ON,&wake,1U)!=HAL_OK) goto restore;
  HAL_Delay(5U);
  power_touched=true;
  uint8_t forced=pwr|CFG_PD_FORCE_VBUS_MASK;
  hal_status_t wr=i2c_write_reg8(I2C_BUS_LOCAL,CFG_PD_I2C_ADDR,CFG_PD_REG_PWR_CTL2,&forced,1U);
  g_pd_power_write_status=(uint32_t)wr;
  HAL_Delay(5U);
  hal_status_t rd=i2c_read_reg8(I2C_BUS_LOCAL,CFG_PD_I2C_ADDR,CFG_PD_REG_PWR_CTL2,&check,1U);
  g_pd_power_read_status=(uint32_t)rd;
  g_pd_power_forced_readback=check;
  report_printf("PD EN_VBUS write HAL=%lu read HAL=%lu requested=%02X readback=%02X\r\n",(uint32_t)wr,(uint32_t)rd,forced,check);
  if(wr!=HAL_OK||rd!=HAL_OK||check!=forced) goto restore;
  g_pd_power_result=1U;
  for(unsigned i=0;i<CFG_PD_POWER_TEST_SAMPLES;i++)
  {
    HAL_Delay(CFG_PD_POWER_TEST_INTERVAL_MS);
    uint8_t s1=0,s2=0;
    if(!adc_read(CFG_ADC_PDB_CHANNEL,"PD power FORCED",&mv)||!pd_read(0x30,&s1)||!pd_read(0x31,&s2))
    {g_pd_power_result=3U;break;}
    g_pd_power_mv[i]=mv*CFG_PDB_MUX_DIVIDER;
    g_pd_power_status[i]=((uint32_t)s1<<8)|s2;
    g_pd_power_count=i+1U;
    if(g_pd_power_mv[i]>CFG_PD_POWER_TEST_MAX_MV || (s1&0x5BU)) {g_pd_power_result=4U;break;}
  }
restore:
  {
    bool restored=true;
    if(power_touched)
    {
      bool off=pd_write_checked(CFG_PD_REG_PWR_CTL2,pwr);
      if(!off) off=pd_write_checked(CFG_PD_REG_PWR_CTL2,pwr);
      if(!off)
      {
        /* Fail-safe: remove Port1 external EN if I2C restoration fails. */
        uint8_t b=0;
        if(mcp_read(0x15U,&b)) (void)mcp_write(0x15U,b & (uint8_t)~1U);
      }
      restored=off;
      if(pd_read(CFG_PD_REG_PWR_CTL2,&check)) g_pd_power_pwr_after=check;
      HAL_Delay(300U);
      uint32_t after=0;
      if(adc_read(CFG_ADC_PDB_CHANNEL,"PD power RESTORED",&after))g_pd_power_after_mv=after*CFG_PDB_MUX_DIVIDER;
    }
    if(clock_touched)
    {
      uint8_t attached=0;
      /* Do not stop a newly attached sink's digital clock. */
      if(pd_read(0x30U,&attached) && !(attached&0x80U))
      {
        uint8_t sleep=0U;
        restored=(i2c_write_reg8(I2C_BUS_LOCAL,CFG_PD_I2C_ADDR,CFG_PD_REG_CLK_ON,&sleep,1U)==HAL_OK)&&restored;
      }
    }
    if(mcp_touched)
    {
      restored=mcp_write(CFG_MCP_REG_OLATA,latch|CFG_PDB_MUX_DISABLE_MASK)&&restored;
      restored=mcp_write(CFG_MCP_REG_IODIRA,dir)&&restored;
      restored=mcp_write(CFG_MCP_REG_OLATA,latch)&&restored;
      uint8_t a=0,b=0;
      restored=mcp_read(CFG_MCP_REG_IODIRA,&a)&&mcp_read(CFG_MCP_REG_OLATA,&b)&&a==dir&&b==latch&&restored;
    }
    restored=(i2c_write_byte(I2C_BUS_LOCAL,CFG_TCA9548A_I2C_ADDR,mux)==HAL_OK)&&restored;
    restored=(i2c_read_byte(I2C_BUS_LOCAL,CFG_TCA9548A_I2C_ADDR,&check)==HAL_OK)&&check==mux&&restored;
    g_pd_power_restore=restored?1U:0U;
    if(!restored)g_pd_power_result=5U;
  }
done:
  g_pd_power_request=0U;
  g_pd_power_sequence++;
}

static bool pac_read(uint8_t reg,uint8_t *v) { return i2c_read_reg8(I2C_BUS_SMBUS,CFG_PAC1720_I2C_ADDR,reg,v,1U)==HAL_OK; }
static bool pac_word(uint8_t reg,uint16_t *value)
{
  /* DS20005386C section 6.1: high-byte read latches its matching low byte. */
  uint8_t hi,lo;
  if(!pac_read(reg,&hi)||!pac_read(reg+1,&lo)) return false;
  *value=((uint16_t)hi<<8)|lo;
  return true;
}
static bool pac_measure(unsigned ch,uint32_t *mv,int32_t *ma)
{
  uint16_t v=0,a=0;
  uint8_t sense_cfg=0;
  if(!pac_word(ch?CFG_PAC_REG_VSOURCE2:CFG_PAC_REG_VSOURCE1,&v)||
     !pac_word(ch?CFG_PAC_REG_VSENSE2:CFG_PAC_REG_VSENSE1,&a)||
     !pac_read(ch?CFG_PAC_REG_VSENSE2_CONFIG:CFG_PAC_REG_VSENSE1_CONFIG,&sense_cfg)) return false;
  *mv=((uint32_t)(v>>5)*40000U+1024U)/2048U;
  unsigned sample=(sense_cfg>>4)&7U;
  unsigned bits=sample<5U?6U+sample:11U;
  unsigned divisor=(1U<<bits)-1U;
  int32_t signed_raw=(int16_t)a;
  signed_raw >>= (16U-(bits+1U));
  uint32_t fsr_uv=10000U<<(sense_cfg&3U);
  *ma=(int32_t)(((int64_t)signed_raw*fsr_uv*1000)/(divisor*CFG_PAC_SHUNT_UOHM));
  report_printf(REPORT_INDENT "PAC ch%u raw V=%04X I=%04X cfg=%02X: %lumV %ldmA\r\n",ch+1,v,a,sense_cfg,*mv,*ma);
  return true;
}

test_status_t test_usb_power(char *detail,size_t len)
{
  uint8_t config=0,rate=0,vconfig=0;
  if(!i2c_bus_init(I2C_BUS_SMBUS)||!pac_read(CFG_PAC_REG_CONFIG,&config)||!pac_read(CFG_PAC_REG_RATE,&rate)||!pac_read(CFG_PAC_REG_VSOURCE_CONFIG,&vconfig))
  {fmt_snprintf(detail,len,"PAC config read failed");return TEST_FAIL;}
  report_printf(REPORT_INDENT "PAC cfg=%02X rate=%02X Vsample=%02X; shunts=20mOhm\r\n",config,rate,vconfig);
  board_gpio_input(CFG_USB_POWER_PORT,CFG_USB_A1_FAULT_PIN|CFG_USB_A2_FAULT_PIN|CFG_PAC_ALERT_PIN,HAL_GPIO_PULL_NO);
  board_gpio_output(CFG_USB_POWER_PORT,CFG_USB_A1_ENABLE_PIN|CFG_USB_A2_ENABLE_PIN,0U);
  HAL_Delay(CFG_USB_A_SETTLE_MS);
  uint32_t mv[2]={0};int32_t ma[2]={0};
  bool ok=(config&0x1BU)==0U;
  report_printf(REPORT_INDENT "USB-A switches OFF baseline:\r\n");
  for(unsigned ch=0;ch<2;ch++)
  {
    ok=pac_measure(ch,&mv[ch],&ma[ch])&&ok;
    ok=mv[ch]<CFG_USB_A_OFF_MAX_MV && ok;
  }
  board_gpio_write(CFG_USB_POWER_PORT,CFG_USB_A1_ENABLE_PIN|CFG_USB_A2_ENABLE_PIN,CFG_USB_A_ENABLE_ACTIVE_LEVEL);
  HAL_Delay(CFG_USB_A_SETTLE_MS);
  report_printf(REPORT_INDENT "USB-A switches ON (PD0/PD1 high), left enabled:\r\n");
  for(unsigned ch=0;ch<2;ch++)
  {
    ok=pac_measure(ch,&mv[ch],&ma[ch])&&ok;
    ok=mv[ch]>=CFG_USB_A_MIN_MV && mv[ch]<=CFG_USB_A_MAX_MV && ok;
  }
  unsigned f1=HAL_GPIO_ReadPin(CFG_USB_POWER_PORT,CFG_USB_A1_FAULT_PIN)==HAL_GPIO_PIN_SET;
  unsigned f2=HAL_GPIO_ReadPin(CFG_USB_POWER_PORT,CFG_USB_A2_FAULT_PIN)==HAL_GPIO_PIN_SET;
  report_printf(REPORT_INDENT "FAULTn host1=%u host2=%u PAC_ALERTn=%u\r\n",f1,f2,
                HAL_GPIO_ReadPin(CFG_USB_POWER_PORT,CFG_PAC_ALERT_PIN)==HAL_GPIO_PIN_SET?1U:0U);
  report_printf(REPORT_INDENT "Current is UNCOMPENSATED: %u-ohm sense resistors and SENSE+ typ 100uA bias predict about -500mA offset.\r\n", CFG_PAC_SENSE_SERIES_OHM);
  report_printf(REPORT_INDENT "PASS covers power switching, voltage and fault inputs; current accuracy is NOT validated.\r\n");
  fmt_snprintf(detail,len,"USB-A1=%lumV %ldmA; USB-A2=%lumV %ldmA; FAULTn=%u/%u",mv[0],ma[0],mv[1],ma[1],f1,f2);
  return ok&&f1&&f2?TEST_PASS:TEST_FAIL;
}

void test_usb_live_poll(void)
{
  g_usb_diag_configured=cdc_is_configured();g_usb_diag_dtr=cdc_is_open();g_usb_diag_crs=cdc_crs_synced();
}

test_status_t test_usb_cdc(char *detail,size_t len)
{
  uint32_t start=HAL_GetTick();
  while(!cdc_is_configured() && HAL_GetTick()-start<3000U) HAL_Delay(10);
  test_usb_live_poll();
  bool attached=board_usb_host_attached();
  fmt_snprintf(detail,len,"nATTACHED=%u configured=%lu DTR=%lu CRS=%lu; host echo separate",
               attached?0U:1U,g_usb_diag_configured,g_usb_diag_dtr,g_usb_diag_crs);
  return attached&&g_usb_diag_configured?TEST_PASS:TEST_FAIL;
}

test_status_t test_controls(char *detail,size_t len)
{
  board_gpio_input(CFG_PGOOD_PORT,CFG_PGOOD_PIN,HAL_GPIO_PULL_NO);
  board_gpio_input(CFG_CAN_TERM_PORT,CFG_CAN_TERM_PIN,HAL_GPIO_PULL_NO);
  unsigned good=HAL_GPIO_ReadPin(CFG_PGOOD_PORT,CFG_PGOOD_PIN)==HAL_GPIO_PIN_SET;
  unsigned term=HAL_GPIO_ReadPin(CFG_CAN_TERM_PORT,CFG_CAN_TERM_PIN)==HAL_GPIO_PIN_SET;
  report_printf(REPORT_INDENT "PGOOD_COMBINED PE3=%u; CAN_TERM PE5=%u (external pull-up retained)\r\n",good,term);
  report_printf(REPORT_INDENT "CAN_LINKDET/PWREN PD14: excluded, user confirms not connected\r\n");
  report_printf(REPORT_INDENT "HEARTBEAT PA8 TIM2_CH4: PSC=%lu ARR=%lu CCR4=%lu enabled=%u\r\n",
                TIM2->PSC,TIM2->ARR,TIM2->CCR4,(TIM2->CR1&TIM_CR1_CEN)?1U:0U);
  uint32_t low=CFG_HEARTBEAT_PWM_STEPS, high=0U, previous=TIM2->CCR4;
  bool rising=false, falling=false;
  for(unsigned i=0;i<32U;i++)
  {
    HAL_Delay(100U);
    uint32_t duty=TIM2->CCR4;
    if(duty<low)low=duty;
    if(duty>high)high=duty;
    rising=rising || duty>previous; falling=falling || duty<previous;
    previous=duty;
  }
  bool fade=(TIM2->CR1&TIM_CR1_CEN) && (TIM2->CCER&TIM_CCER_CC4E) && rising && falling && low<10U && high>850U;
  report_printf(REPORT_INDENT "PWM fade 3.2s sample: CCR4 min=%lu max=%lu rising=%u falling=%u; visual LED confirmation separate\r\n",low,high,rising,falling);
  fmt_snprintf(detail,len,"PGOOD=%u CAN_TERM=%u; heartbeat fade=%s",good,term,fade?"OK":"FAIL");
  return good&&term&&fade?TEST_PASS:TEST_FAIL;
}
