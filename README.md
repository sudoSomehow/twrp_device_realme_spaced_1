Realme 8i/Narzo 50 Device Tree - spaced
================================================================

## Specifications

Basic   | Spec Sheet
-------:|:-------------------------
CPU     | Octa-core (2x2.05 GHz Cortex-A76 & 6x2.0 GHz Cortex-A55)
Chipset | MediaTek Helio G96 (12 nm)
GPU     | Mali-G57 MC2
Memory  | 4/6 GB
Shipped Android Version | Android 11, realme UI 2.0 
Storage | 64/128 GB (UFS 2.1)
MicroSD | Up to 512 GB 
Battery | Li-Po 5000 mAh, non-removable
Dimensions | 164.1 x 75.5 x 8.5 mm (6.46 x 2.97 x 0.33 in)
Display | 1080 x 2412 pixels, 6.6" IPS LCD 120 Hz, 20.1:9 ratio (~400 ppi density)
Rear Camera  | Triple : 50 MP; 2MP(depth); 2MP(macro)
Front Camera | Single: 16 MP

## OrangeFox Format Data

The OrangeFox `fox_12.1` build hook (`vendorsetup.sh` → `build/apply_fixes.py`)
patches the full `/data` format path. The Trustonic `mobicore` service can keep
files open on userdata even after a lazy unmount. Recovery waits for it to stop
before unmounting, then requests a restart when the operation ends if recovery
stopped it. If removal of the userdata encryption mapping fails, recovery stops
before calling the formatter. Boot-time decryption and the normal wipe that
preserves internal storage are unchanged.

To validate on a test phone, build and boot the patched recovery, unlock
existing encrypted `/data`, and confirm internal storage is readable. Back up
anything you need first: **Wipe → Format Data erases internal storage**. Run
Format Data with `mobicore` initially running. In `/tmp/recovery.log`, confirm
F2FS formatting succeeded without an encryption-mapping removal error or
`In use by the system!`. Reboot into Android and confirm it can recreate `/data`.
