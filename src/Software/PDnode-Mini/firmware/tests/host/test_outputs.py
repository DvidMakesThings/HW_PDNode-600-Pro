#!/usr/bin/env python3
"""!
@file    test_outputs.py
@brief   Exercise the real Outputs assets in Chromium with a simulated HTTP API.
         Requires Python playwright and its Chromium runtime. No device is used.
         Optional argument: directory for desktop/mobile screenshots.
"""
import json
import math
from pathlib import Path
import sys
import tempfile
from urllib.parse import parse_qs, urlsplit
from playwright.sync_api import sync_playwright

WEB = Path(__file__).resolve().parents[2] / "web"


def main():
    """!
    @brief  Check actual browser rendering, smoothing, controls and CSV download.
    @param  None
    @return None (assertions fail the process).
    """
    params = {
        "pd.count": 4, "usba.count": 2, "sys.label": "Measurement test", "sys.health": 0,
        "sys.unsaved": 0, "sys.restart_required": 0, "fw.state": 0, "auth.enabled": 0,
        "in.voltage": 18020, "in.current": 2345, "in.power": 42257, "in.pgood": 1,
        "net.link": 1, "net.active_ip": "192.168.0.24", "net.speed": 100,
        "can.supply": 0, "can.termination": 1, "can.peer": 1, "usb.role": 1, "usb.stick": 0,
        "usb.front_fault": 0, "usba.monitor_ok": 1, "pd.current_source": 0, "sys.meas_clearing": 0,
    }
    for kind, count in [("pd", 4), ("usba", 2)]:
        for field in ["enable", "present", "comm_ok", "attached", "state"]:
            params[f"{kind}.{field}"] = [1] * count
        for field in ["pps", "current_limit", "mismatch", "temp_warning", "profile_state", "fault", "fault_state", "limit_status"]:
            params[f"{kind}.{field}"] = [0] * count
        params[f"{kind}.name"] = [f"Load {i + 1}" for i in range(count)]
    params.update({"pd.pdo": [2] * 4, "pd.measured_voltage": [9001, 15002, 20003, 5004],
                   "pd.measured_current": [None] * 4, "pd.measured_power": [None] * 4,
                   "pd.contract_voltage": [9000, 15000, 20000, 5000], "pd.contract_current": [3000] * 4,
                   "pd.contract_power": [27000, 45000, 60000, 15000],
                   "usba.voltage": [5010, 5020], "usba.current": [250, 125], "usba.power": [1252, 627]})
    records = []
    for channel in range(7):
        rows = []
        for second in range(301, 601):
            voltage = round((18 if channel == 6 else 5 + channel) * 1000 + math.sin(second / 13) * 80)
            current = None if channel < 4 else round(400 + math.sin(second / 9) * 250 + (second % 3) * 120)
            if second in [410, 411]:
                voltage = None
            power = None if voltage is None or current is None else voltage * current // 1000
            rows.append([1, second, voltage, current, power])
        records.append(rows)
    writes = []
    history_down = [False]
    flaky_csv = set()

    def route(request_route):
        """!
        @brief  Serve assets or a bounded measurement response without a network.
        @param  request_route  Playwright route.
        @return None
        """
        request = request_route.request
        url = urlsplit(request.url)
        query = parse_qs(url.query)
        if url.path == "/api/meta":
            request_route.fulfill(json=[])
        elif url.path == "/api/params":
            request_route.fulfill(json=params)
        elif url.path == "/api/set":
            writes.append(request.post_data)
            if "sys.clear_meas_history=1" in (request.post_data or ""):
                params["sys.meas_clearing"] = 1
            request_route.fulfill(json={"ok": True})
        elif url.path in ["/api/history", "/api/history.csv"] and history_down[0]:
            request_route.abort()
        elif url.path == "/api/history.csv" and "on" in flaky_csv and request.url not in flaky_csv:
            flaky_csv.add(request.url)
            request_route.abort("connectionreset")
        elif url.path in ["/api/history", "/api/history.csv"]:
            channel = int(query.get("channel", [0])[0])
            cursor = int(query.get("cursor", [0])[0])
            offset = max(0, cursor - 1000)
            rows = records[channel][offset:offset + 64]
            next_cursor = 1000 + offset + len(rows)
            if url.path.endswith(".csv"):
                csv = "timestamp,boot_id,uptime_s,voltage_V,current_A,power_W\r\n" if not cursor else ""
                for boot, time, voltage, current, power in rows:
                    csv += f"boot-{boot}+{time}s,{boot},{time}," + ",".join(
                        "" if value is None else f"{value / 1000:.3f}" for value in [voltage, current, power]) + "\r\n"
                request_route.fulfill(content_type="text/csv", body=csv, headers={
                    "X-History-Next": str(next_cursor), "X-History-End": "1300", "X-History-Gaps": "0"})
            else:
                request_route.fulfill(json={"next": next_cursor, "end": 1300, "now": 600, "boot": 1,
                                           "dropped": 0, "errors": 0, "gaps": 0, "records": rows})
        else:
            file = WEB / ("index.html" if url.path == "/" else url.path.lstrip("/"))
            if not file.is_file():
                request_route.fulfill(status=404)
                return
            content_type = {".js": "text/javascript", ".css": "text/css", ".html": "text/html"}[file.suffix]
            request_route.fulfill(content_type=content_type, body=file.read_text().replace("@WEB_TAG@", "test"))

    with sync_playwright() as playwright, tempfile.TemporaryDirectory() as temp:
        browser = playwright.chromium.launch()
        page = browser.new_page(viewport={"width": 1440, "height": 1100}, device_scale_factor=1)
        errors = []
        page.on("pageerror", lambda error: errors.append(str(error)))
        page.route("**/*", route)
        page.goto("http://pdnode.test/")
        page.wait_for_function("typeof historyChannels !== 'undefined' && historyChannels.every(c => c.records.length === 300)")
        assert page.locator("canvas").count() == 6
        assert page.locator("#dpd1A").inner_text() == "--"
        assert page.locator("#dpd1W").inner_text() == "--"
        assert page.locator("#dpd1CA").inner_text() == "3.00"
        assert page.get_by_text("Per-port current and power: not measured on this hardware revision.").count() == 4
        assert page.get_by_text("axis").count() == 0
        print("PASS six port graphs, PD current box stays unavailable, measured/negotiated values")
        sidebar = page.locator("#sidebar")
        assert page.locator("main").get_by_text("Supply input", exact=True).count() == 0
        assert sidebar.locator("#sInV").inner_text() != "-" and sidebar.locator("#sInS").inner_text() == "normal"
        assert sidebar.locator("#sNetA").inner_text() == "192.168.0.24"
        assert sidebar.locator('[data-history="6"]').count() == 1
        for height in [720, 915]:
            page.set_viewport_size({"width": 1440, "height": height})
            page.wait_for_timeout(50)
            assert page.evaluate("byId('sidebar').scrollHeight <= byId('sidebar').clientHeight"), height
        page.set_viewport_size({"width": 1440, "height": 1100})
        print("PASS supply input, network and supply history download are in the side menu, which needs no scrolling")
        smoothed = page.evaluate("""() => {
          const rows = [[1,1,1000,0],[1,2,3000,null],[1,3,5000,300],[1,10,9000,600]];
          const before = JSON.stringify(rows);
          return [historySmooth(rows,2), historySmooth(rows,3), before === JSON.stringify(rows)];
        }""")
        assert smoothed == [[[1, 1], [2, 2], [3, 3], [10, 9]], [[1, 0], [2, None], [3, .3], [10, .6]], True]
        print("PASS smoothing resets on gaps/unavailable samples and preserves raw values")
        assert page.evaluate("historyChannels.slice(0,4).every(c => c.records.every(r => r[3] === null && r[4] === null))")
        colored = page.evaluate("""() => {
          const canvas = document.getElementById('history4');
          const pixels = canvas.getContext('2d').getImageData(55,20,canvas.width-110,115).data;
          let blue=0, orange=0;
          for(let i=0;i<pixels.length;i+=4){
            if(pixels[i+2]>pixels[i]*1.3 && pixels[i+3]>100) blue++;
            if(pixels[i]>pixels[i+2]*1.3 && pixels[i+3]>100) orange++;
          }
          return [blue,orange];
        }""")
        assert min(colored) > 100, colored
        def line_colours(channel):
            return page.evaluate("""(channel) => {
              const canvas = document.getElementById('history' + channel);
              const pixels = canvas.getContext('2d').getImageData(55,20,canvas.width-110,115).data;
              let orange=0, red=0;
              for(let i=0;i<pixels.length;i+=4){
                const [r,g,b,a] = [pixels[i],pixels[i+1],pixels[i+2],pixels[i+3]];
                if (a < 100 || r < 200) continue;
                if (g > 150 && b < 140) orange++;
                if (g < 130 && b > 80 && b < 160) red++;
              }
              return [orange, red];
            }""", channel)
        pd_orange, pd_red = line_colours(0)
        usb_orange, usb_red = line_colours(4)
        assert pd_orange < 20 and pd_red > 100, (pd_orange, pd_red)
        assert usb_orange > 100 and usb_red < 20, (usb_orange, usb_red)
        assert page.locator("#history0").locator("xpath=..").get_by_text("Total current of the unit (A)").count() == 1
        print("PASS PD graphs show the total current of the unit in red and no port current; USB-A graphs unchanged")
        print("PASS voltage and current curves render on independent axes")
        page.locator("#dpd1S").click()
        page.wait_for_function("!busy")
        assert any("pd.enable.1=0" in write for write in writes)
        print("PASS existing output switch still sends its original control command")
        params["pd.enable"][1] = 0
        params["pd.state"][1] = 0
        params["pd.measured_voltage"][1] = 0
        params["pd.measured_current"][1] = 0
        params["pd.measured_power"][1] = 0
        page.evaluate("refresh()")
        page.wait_for_function("document.getElementById('historyStatus1').textContent === 'Port off: nothing logged'")
        assert [page.locator(f"#dpd2{field}").inner_text() for field in "VAW"] == ["0.00", "0.00", "0.0"]
        assert page.evaluate("historyChannels[1].records.length === 0 && historyChannels[0].records.length === 300")
        params["pd.enable"][1] = 1
        params["pd.state"][1] = 1
        page.evaluate("refresh()")
        page.wait_for_function("document.getElementById('historyStatus1').textContent !== 'Port off: nothing logged'")
        assert page.evaluate("historyChannels[1].records.length === 0")
        print("PASS a port that is off shows 0, clears its graph, and old samples do not return when it is on again")
        history_down[0] = True
        page.evaluate("refresh()")
        page.wait_for_function("document.getElementById('historyStatus0').textContent.startsWith('Connection interrupted')")
        assert page.evaluate("historyChannels.every((c, i) => (i == 1 || c.records.length === 300) && c.cursor > 0)")
        page.evaluate("historyDraw(4)")
        assert page.evaluate("""() => {
          const canvas = document.getElementById('history4');
          const pixels = canvas.getContext('2d').getImageData(55,20,canvas.width-110,115).data;
          let blue = 0;
          for (let i = 0; i < pixels.length; i += 4) if (pixels[i+2] > pixels[i]*1.3 && pixels[i+3] > 100) blue++;
          return blue > 100;
        }""")
        history_down[0] = False
        page.evaluate("refresh()")
        page.wait_for_function("document.getElementById('historyStatus0').textContent === '1-second samples'")
        assert page.evaluate("historyChannels.every((c, i) => i == 1 || c.records.length === 300)")
        print("PASS an interrupted connection keeps the graphs and resumes from the last cursor")
        downloads = []
        page.on("download", lambda download: downloads.append(download))
        # Start and cancel in one task: the simulated export is too fast for two separate clicks.
        page.evaluate("() => { const button = document.querySelector('[data-history=\"0\"]'); button.click(); button.click(); }")
        page.wait_for_function("!historyDownloading")
        assert not downloads, [item.suggested_filename for item in downloads]
        assert page.locator('[data-history="0"]').inner_text() == "Download history CSV"
        print("PASS cancel stops an export without downloading a partial file")
        for channel in [0, 6]:
            with page.expect_download() as downloaded:
                page.locator(f'[data-history="{channel}"]').click()
            download = downloaded.value
            file = Path(temp) / download.suggested_filename
            download.save_as(file)
            lines = file.read_text().splitlines()
            assert len(lines) == 301
            assert lines[0] == "timestamp,boot_id,uptime_s,voltage_V,current_A,power_W"
            assert [int(line.split(",")[2]) for line in lines[1:]] == list(range(301, 601))
            if channel == 0:
                assert all(line.endswith(",,") for line in lines[1:])
            print(f"PASS channel {channel} CSV download assembles one chronological file with missing fields")
        flaky_csv.add("on")
        with page.expect_download() as downloaded:
            page.locator('[data-history="4"]').click()
        file = Path(temp) / "flaky.csv"
        downloaded.value.save_as(file)
        lines = file.read_text().splitlines()
        assert len(lines) == 301 and len(flaky_csv) > 5, (len(lines), len(flaky_csv))
        assert [int(line.split(",")[2]) for line in lines[1:]] == list(range(301, 601))
        flaky_csv.clear()
        print("PASS a CSV download retries refused or cut connections and still assembles the complete file")
        dialogs = []
        page.on("dialog", lambda dialog: (dialogs.append(dialog.message), dialog.accept()))
        page.locator("#sClear").click()
        page.wait_for_function("document.getElementById('historyStatus0').textContent === 'Clearing the history...'")
        assert dialogs and "Erase the measurement history" in dialogs[0]
        assert any("sys.clear_meas_history=1" in write for write in writes)
        assert page.evaluate("historyChannels.every(c => c.records.length === 0 && c.cursor === 0)")
        assert page.locator("#sClear").is_disabled() and page.locator("#sClear").inner_text() == "Clearing..."
        params["sys.meas_clearing"] = 0
        page.evaluate("refresh()")
        page.wait_for_function("historyChannels[0].records.length === 300 && !byId('sClear').disabled")
        print("PASS Clear in the side menu asks first, empties all graphs while the device clears, then follows again")
        screenshots = Path(sys.argv[1]) if len(sys.argv) > 1 else None
        if screenshots:
            screenshots.mkdir(parents=True, exist_ok=True)
            page.screenshot(path=str(screenshots / "outputs-desktop.png"), full_page=True)
        page.set_viewport_size({"width": 390, "height": 844})
        page.wait_for_timeout(200)
        assert page.evaluate("document.documentElement.scrollWidth <= window.innerWidth")
        assert page.locator("#history0").evaluate("canvas => canvas.clientWidth > 200")
        if screenshots:
            page.screenshot(path=str(screenshots / "outputs-mobile.png"), full_page=True)
        assert not errors, errors
        print("PASS mobile layout has no horizontal overflow; browser has no script errors")
        browser.close()


if __name__ == "__main__":
    main()
