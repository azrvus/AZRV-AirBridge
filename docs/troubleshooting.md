# Troubleshooting

- USB permission errors in a sandbox are not evidence of a faulty board. Use an
  authorized hardware-access command; do not change system permissions globally.
- A busy serial port may mean Serial Monitor is open. Close it before retrying.
- ESP32-S2/S3/C-series targets are not substitutes for the verified original ESP32.
- Successful compilation does not prove Bluetooth initialization or audio works.
- CLI needs access to its normal Arduino cache directories for compilation.
- The installed core 4.0.0 splits legacy A2DP APIs into a separate header.
  Use the evaluated library revision; verify runtime behavior before changing cores.
