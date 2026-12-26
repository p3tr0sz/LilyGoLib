"""serial_log.py <port> <file>: writes the watch's serial output to a private file, with the time of each line."""
import os, sys, time, serial
port, path = sys.argv[1:3]
out = os.fdopen(os.open(path, os.O_WRONLY | os.O_CREAT | os.O_APPEND, 0o600), "w", buffering=1, errors="replace")
while True:
    try:
        s = serial.Serial(); s.port, s.baudrate, s.timeout, s.dtr, s.rts = port, 115200, 1, False, False
        s.open(); out.write(time.strftime("%H:%M:%S ") + "--- port opened\n")
        while True:
            line = s.readline()
            if line: out.write(time.strftime("%H:%M:%S ") + line.decode("utf-8", "replace").rstrip() + "\n")
    except (serial.SerialException, OSError) as error:
        out.write(time.strftime("%H:%M:%S ") + f"--- port lost: {error}\n"); time.sleep(3)
