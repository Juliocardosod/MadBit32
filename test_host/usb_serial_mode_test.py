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
        self.assertIn("-D ARDUINO_USB_MODE=0", platformio)
        self.assertIn("-D ARDUINO_USB_CDC_ON_BOOT=1", platformio)


if __name__ == "__main__":
    unittest.main()
