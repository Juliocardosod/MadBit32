import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class UsbSerialModeTest(unittest.TestCase):
    def test_mass_storage_feature_is_removed(self):
        self.assertFalse((ROOT / "include/UsbMassStorage.h").exists())
        for relative_path in ("src/main.cpp", "include/StateMachine.h"):
            source = (ROOT / relative_path).read_text(encoding="utf-8")
            for removed_symbol in (
                "UsbMassStorage",
                "USBMSC",
                "TELA_USB_STORAGE",
                "usbStorageReady",
            ):
                with self.subTest(path=relative_path, symbol=removed_symbol):
                    self.assertNotIn(removed_symbol, source)

    def test_native_usb_serial_is_enabled_at_boot(self):
        platformio = (ROOT / "platformio.ini").read_text(encoding="utf-8")
        self.assertIn("-D ARDUINO_USB_MODE=1", platformio)
        self.assertNotIn("-DARDUINO_USB_MODE=1", platformio)
        self.assertIn("-D ARDUINO_USB_CDC_ON_BOOT=1", platformio)

    def test_upload_uses_usb_serial_jtag_reset_sequence(self):
        platformio = (ROOT / "platformio.ini").read_text(encoding="utf-8")
        self.assertIn("upload_protocol = esptool", platformio)
        self.assertIn("board_upload.before_reset = usb-reset", platformio)
        self.assertIn("board_upload.after_reset = watchdog-reset", platformio)


if __name__ == "__main__":
    unittest.main()
