# AMIPASS - Recover AMI BIOS passwords from firmware dumps
Tool for AMI BIOS password decryption. Based on AMITSEDecrypt by EineWildeStehlampe, clanked over to C by Claude.

<img width="323" height="232" alt="AP_WIN" src="https://github.com/user-attachments/assets/e229b71a-bb3d-479f-af10-594f21395826" />
<img width="323" height="232" alt="AP_MAC" src="https://github.com/user-attachments/assets/1bb832da-661e-4d84-bfb0-5f0bf5a5041d" />


## Disclaimer
This tool is intended for legitimate recovery and maintenance of systems you own or are authorized to service. Do not use it to bypass access controls on systems without permission.

## Installation and usage
Download the latest binary for your platform from the [GitHub Releases](../../releases/latest) page.

### Windows
Extract the downloaded archive and run AMIPASS.exe.

Using the "Select firmware image..." button, point the tool to your BIOS dump and press "Recover password". The output window will show possible matches.

### Linux
Extract the downloaded archive and run amipass_cli by passing the BIOS dump path like:

``./amipass_cli /home/user/bios.bin``

### macOS
Extract the downloaded archive and run AMIPASS.

Using the "Select firmware image..." button, point the tool to your BIOS dump and press "Recover password". The output window will show possible matches.

## Building
### Windows
Install Visual Studio build tools, and from VS Tools Command Prompt run ``build_windows.bat``.

### Linux
With ``musl-tools`` installed, run ``CC=musl-gcc ./build_linux.sh --static``.

### macOS
With Xcode command line tools installed, run ``./build_macos.sh``.

## Acknowledgements
EineWildeStehlampe - [AMITSEDecrypt Python script](https://www.badcaps.net/forum/troubleshooting-hardware-devices-and-electronics-theory/troubleshooting-laptops-tablets-and-mobile-devices/bios-requests-only/90500-amitsesetup-decryptor)

Nikolaj Schlej - [UEFITool / UEFIExtract](https://github.com/LongSoft/UEFITool)
