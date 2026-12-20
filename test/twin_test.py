import json,sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from twin import request
class Port:
    def write(self,data):
        value=json.loads(data)
        assert value["command"]=="telemetry" and value["arguments"]=={}
        self.rows=iter([b"boot",b'{"version":1,"request_id":"wrong"}',data])
    def readline(self):
        return next(self.rows)
class Tests(unittest.TestCase):
    def test_matching(self):
        self.assertEqual(request(Port(),"telemetry",{})["command"],"telemetry")
    def test_cli_port(self):
        from unittest.mock import MagicMock, patch
        from twin import main
        serial = MagicMock()
        serial.Serial.return_value.__enter__.return_value = Port()
        with patch.dict(sys.modules, {"serial": serial}), patch.object(sys, "argv", ["twin.py", "TEST_PORT"]), patch("builtins.print"):
            main()
        serial.Serial.assert_called_once_with("TEST_PORT", 115200, timeout=.5, write_timeout=1)
    def test_max(self):
        with self.assertRaises(ValueError):request(Port(),"script.upload",{"source":"a"*512})
if __name__=="__main__":unittest.main()
