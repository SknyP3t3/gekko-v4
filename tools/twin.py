"""Trusted USB console and telemetry journal. Requires pyserial."""
import argparse
import json
import time
from getpass import getpass

def request(port, cmd, args):
    rid = str(time.monotonic_ns())
    data = json.dumps(dict(version=1, request_id=rid, command=cmd, arguments=args),
                      separators=(",", ":")).encode("ascii")
    if len(data)>512:
        raise ValueError("USB request too long")
    port.write(data+b"\n")
    end=time.monotonic()+5
    while time.monotonic()<end:
        try:
            value=json.loads(port.readline())
        except (ValueError, UnicodeError):
            continue
        if isinstance(value,dict) and value.get("request_id")==rid and value.get("version")==1:
            return value
    raise TimeoutError("No matching GEKKO response")

def main():
    import serial
    parser=argparse.ArgumentParser()
    parser.add_argument("port")
    parser.add_argument("command",nargs="?",default="telemetry")
    parser.add_argument("--watch",action="store_true")
    parser.add_argument("--source")
    parser.add_argument("--sf",type=int)
    parser.add_argument("--ms",type=int)
    opts=parser.parse_args()
    args={k:v for k,v in vars(opts).items() if k in ("source","sf","ms") and v is not None}
    if opts.watch and opts.command!="telemetry":
        parser.error("Watch supports telemetry only")
    with serial.Serial(opts.port,115200,timeout=.5,write_timeout=1) as port:
        if opts.command in ("script.upload","radio.config","boot.config","sleep","reboot","experiment.start","experiment.stop","journal.save"):
            args["pin"]=int(getpass("Tap PRG inside GEKKO Terminal. Enter OLED PIN: "))
        while True:
            print(json.dumps(request(port,opts.command,args)),flush=True)
            if not opts.watch:break
            time.sleep(1)
if __name__=="__main__":
    main()
