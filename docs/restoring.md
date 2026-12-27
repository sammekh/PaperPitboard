# Going back

From easy to thorough. The commands are for Windows; on macOS and Linux write `python3` instead of `py`.

## Start the firmware you had before

It is still on the device, unless you chose its place yourself with `--place`. Hold **Back** and the side key **Up**
while switching on, or from a computer:

```sh
py install.py switch
```

## Put the whole device back as it was

This needs the backup the script made at the first installation. Use the backup of this very device: it holds settings
that belong to it.

```sh
py install.py restore x3-backup-<date>.bin
```

Leave the cable in until it is done, about five minutes. Afterwards everything is as on the day of the backup.

If you don't have the script any more, esptool alone does the same:

```sh
py -m esptool --chip esp32c3 -b 921600 write-flash 0x0 x3-backup-<date>.bin
```

## Without a backup

Install Xteink's official firmware the way Xteink describes.

## The screen stays empty or it restarts all the time

The part of the chip that receives a firmware over USB can't be overwritten, so a bad firmware doesn't break the
device for good.

1. Plug it in, press and release the small Reset button, then press the power key.
2. As soon as the computer shows the port, run the restore above. If the port comes and goes, start the command first
   and press the Reset button while it waits.
