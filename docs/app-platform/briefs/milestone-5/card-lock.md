# Unit card-lock: an unmount never hits a read of another task

Found by the reviews of `unit/m5-sd-card`, read only, never seen: `LilyGoUltra::uninstallSD()` (`src/LilyGoWatchUltra.cpp:611`) calls `SD.end()` without the lock of the SPI bus; the pager
takes it (`src/LilyGo_LoRa_Pager.cpp:871`), without a time limit. If the card is pulled while music plays from it, the audio task may be inside a read when the UI thread unmounts. Since
`CardStorage::poll()` one look at the slot is enough to get there. USB Disk, BadUSB and NES are named as well (docs/app-platform-status.md, "Known problems").

Wanted: the smallest repair that is right.
1. Read first who reads the card in which task and which lock each holds (audio, USB disk, NES, BadUSB, web, Files, recorder, light sleep, factory reset). Is the SPI lock really held through a whole read, or only for each
   transfer? Is it recursive? Who already holds it when uninstallSD() or installSD() is called (`LilyGoWatchUltra.cpp:773, 932`)? A deadlock would be worse than today's fault.
2. FatFs objects after the unmount: an open `File` that is read after `SD.end()`: error or use of freed memory? If the bus lock does not solve that, say what would (for example music is told to stop before the unmount),
   and propose it before writing it.
3. No wait without a limit in the UI thread: what happens when the lock does not come (try later: the state stays, as `CardStorage` already does for a busy bus).
4. Tests on the host for what is outside the board library; for the library what the structure or a text check can hold.
Report the findings and the way you choose to "main" before a change larger than about 30 lines.
