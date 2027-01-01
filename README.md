# AMIPASS - Recover AMI BIOS passwords from firmware dumps
Tool for AMI BIOS password decryption. Based on AMITSEDecrypt by EineWildeStehlampe, clanked over to C by Claude.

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


## Acknowledgements
EineWildeStehlampe - [AMITSEDecrypt Python script](https://www.badcaps.net/forum/troubleshooting-hardware-devices-and-electronics-theory/troubleshooting-laptops-tablets-and-mobile-devices/bios-requests-only/90500-amitsesetup-decryptor)

Nikolaj Schlej - [UEFITool / UEFIExtract](https://github.com/LongSoft/UEFITool)
