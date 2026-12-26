# Troubleshooting

| What you see | What to do |
|---|---|
| **No saved Wi-Fi network is in range** | The X3 only knows 2.4 GHz. If your router has one name for 2.4 and 5 GHz, that's fine; a 5 GHz-only network isn't. |
| **The Wi-Fi password is wrong** | Forget the network under Settings → Network and add it again. |
| **Wi-Fi works, but there is no internet** | Networks with a login page (hotels, trains) don't work. Use your phone's hotspot. |
| **The data service is busy** | Jolpica-F1 and OpenF1 allow only so many requests. The device waits and tries again by itself; if it still fails, wait a few minutes. |
| **The data service is closed right now** | OpenF1 closes its free access while a session runs, until about 30 minutes after it. |
| **The clock couldn't be set** | Your network blocks time servers (NTP). Try another network, such as your phone's hotspot. |
| **The times are wrong** | Settings → General → Time zone. |
| **Shadows of the last picture** | Settings → Display → Full refresh: choose a smaller number. |
| **The setup page doesn't open on the phone** | Stay in the network PaperPitboard-… even if the phone says it has no internet, and open `http://192.168.4.1`. |
| **"It restarted"** | The firmware crashed. If it happens again, please [report it](../.github/ISSUE_TEMPLATE/bug_report.yml) with a photo of that screen. |
| **It doesn't react at all** | Press and release the small Reset button, then press the power key. See [Going back](restoring.md) if that doesn't help. |

After three crashes in a row the device no longer syncs by itself at start-up, so you can still reach the settings.
