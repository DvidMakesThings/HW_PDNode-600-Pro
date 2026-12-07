"""Request a bounded Port1 EN_VBUS test; firmware restores settings autonomously."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import time
from elftools.elf.elffile import ELFFile
from pyocd.core.helpers import ConnectHelper


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--probe', required=True)
    p.add_argument('--elf', type=Path, default=Path('build/debug/PDnode-Mini_BringUpTest.elf'))
    p.add_argument('--output', type=Path, required=True)
    a = p.parse_args()
    a.output.mkdir(parents=True, exist_ok=False)
    result = {'started_utc': datetime.now(timezone.utc).isoformat(), 'status': 'ERROR',
              'elf_sha256': hashlib.sha256(a.elf.read_bytes()).hexdigest(),
              'note': 'Port1 only; EN_VBUS override, no OTP or protection writes. ADC is 16-sample averaged; VREF+=3400mV.'}
    try:
        with a.elf.open('rb') as f:
            elf = ELFFile(f)
            symbols = elf.get_section_by_name('.symtab')
            fields = ['request', 'sequence', 'result', 'before_mv', 'after_mv', 'count',
                      'restore', 'pwr_before', 'pwr_after', 'mv', 'status',
                      'write_status', 'read_status', 'forced_readback']
            addr = {n: symbols.get_symbol_by_name('g_pd_power_' + n)[0]['st_value'] for n in fields}
            guards = {n: symbols.get_symbol_by_name(n)[0]['st_value'] for n in
                      ['g_test_run_count', 'g_pd_scope_enable', 'g_pd_snapshot_request']}
            segments = [(s['p_paddr'], s.data()) for s in elf.iter_segments()
                        if s['p_type'] == 'PT_LOAD' and s['p_filesz']]
        session = ConnectHelper.session_with_chosen_probe(
            unique_id=a.probe, blocking=False, target_override='stm32c5a3vgt6', frequency=100000,
            connect_mode='attach', auto_unlock=False, no_config=True,
            options={'dap_protocol': 'swd', 'resume_on_disconnect': True})
        if session is None:
            raise RuntimeError('Probe not found')
        with session:
            t = session.target
            for base, data in segments:
                for off in range(0, len(data), 1024):
                    block = data[off:off+1024]
                    if bytes(t.read_memory_block8(base+off, len(block))) != block:
                        raise RuntimeError('Running firmware differs from ELF')
            if not t.read32(guards['g_test_run_count']) or any(t.read32(guards[n]) for n in
                    ['g_pd_scope_enable', 'g_pd_snapshot_request']) or t.read32(addr['request']):
                raise RuntimeError('Tests or another diagnostic are active')
            seq = t.read32(addr['sequence'])
            t.write32(addr['request'], 1)
            deadline = time.monotonic() + 15
            while t.read32(addr['sequence']) == seq:
                if time.monotonic() > deadline:
                    raise TimeoutError('No completion; firmware owns bounded cleanup, inspect board state')
                time.sleep(0.1)
            result.update({n: t.read32(addr[n]) for n in fields if n not in ['mv', 'status']})
            count = result['count']
            if count > 10:
                raise RuntimeError('Invalid sample count')
            result['samples_mv'] = list(t.read_memory_block32(addr['mv'], count))
            result['samples_status_30_31'] = [f'{x:04X}' for x in t.read_memory_block32(addr['status'], count)]
            if result['result'] != 1 or result['restore'] != 1 or result['pwr_before'] != result['pwr_after']:
                raise RuntimeError('Diagnostic rejected/aborted or restoration failed; inspect result fields')
            result['status'] = 'CAPTURED'
    except Exception as exc:
        result['error'] = str(exc)
    finally:
        result['finished_utc'] = datetime.now(timezone.utc).isoformat()
        (a.output / 'result.json').write_text(json.dumps(result, indent=2)+'\n', encoding='utf-8')
        print(json.dumps(result, indent=2))
    return 0 if result['status'] == 'CAPTURED' else 1


if __name__ == '__main__':
    raise SystemExit(main())
