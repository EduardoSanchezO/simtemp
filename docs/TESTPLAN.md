# Test Plan

## T1 Load / Unload 

1. Building and insert the module:

```bash
make && sudo insmod nxp_simtemp.ko
```

2. Checking kernel log for success message:

```bash 
dmesg | tail -n 10
```

Result: 
```txt
[   64.217428] 21:35:28.409884 main     OS Version: #167~18.04.1-Ubuntu SMP Wed May 24 00:51:42 UTC 2023
[   64.219187] 21:35:28.411299 main     Executable: /opt/VBoxGuestAdditions-7.1.4/sbin/VBoxService
               21:35:28.411303 main     Process ID: 1071
               21:35:28.411304 main     Package type: LINUX_64BITS_GENERIC
[   64.665432] 21:35:28.857867 main     7.1.4 r165100 started. Verbose level = 0
[   64.971548] 21:35:29.163943 main     vbglR3GuestCtrlDetectPeekGetCancelSupport: Supported (#1)
[  111.788712] rfkill: input handler disabled
[  115.639114] ISO 9660 Extensions: Microsoft Joliet Level 3
[  115.662055] ISO 9660 Extensions: RRIP_1991A
[  501.337419] nxp_simtemp: Module /dev/nxp_simtemp Correctly loaded 
```
3. Confirmate creation of device and sysfs entries:
```bash
ls /dev/nxp_simtemp
cat /sys/class/nxp_simtemp/nxp_simtemp/{sampling,threshold,mode,stats}
```

```txt
1000
40000
2
samples=188 alerts=188
```


4. Removing module
```bash
sudo rmmod nxp_simtemp
```
```txt
[   64.219187] 21:35:28.411299 main     Executable: /opt/VBoxGuestAdditions-7.1.4/sbin/VBoxService
               21:35:28.411303 main     Process ID: 1071
               21:35:28.411304 main     Package type: LINUX_64BITS_GENERIC
[   64.665432] 21:35:28.857867 main     7.1.4 r165100 started. Verbose level = 0
[   64.971548] 21:35:29.163943 main     vbglR3GuestCtrlDetectPeekGetCancelSupport: Supported (#1)
[  111.788712] rfkill: input handler disabled
[  115.639114] ISO 9660 Extensions: Microsoft Joliet Level 3
[  115.662055] ISO 9660 Extensions: RRIP_1991A
[  501.337419] nxp_simtemp: Module /dev/nxp_simtemp Correctly loaded 
[  753.345834] nxp_simtemp: Module Unloaded
```

## T2 Periodic Read & Timing Accuracy

1. Insert module and set sampling period:

```bash
sudo insmod nxp_simtemp.ko
sudo su
echo 100 > /sys/class/nxp_simtemp/nxp_simtemp/sampling
```
2. Reading several samples 
```bash
dd if=/dev/simtemp bs=24 count=20 status=none | hexdump -C
```
Result:
```txt 
00000000  72 a2 aa a8 00 01 00 00  f8 a7 00 00 03 00 00 00  |r���....��......|
00000010  3e a1 ad ae 00 01 00 00  f8 a7 00 00 03 00 00 00  |>���....��......|
00000020  83 a0 97 b4 00 01 00 00  f8 a7 00 00 03 00 00 00  |.�.�....��......|
00000030  cf 6d ba ba 00 01 00 00  f8 a7 00 00 03 00 00 00  |�m��....��......|
00000040  9c 17 c7 c0 00 01 00 00  f8 a7 00 00 03 00 00 00  |..��....��......|
00000050  ec b8 7f c6 00 01 00 00  f8 a7 00 00 03 00 00 00  |��.�....��......|
00000060  bb a5 97 cc 00 01 00 00  f8 a7 00 00 03 00 00 00  |��.�....��......|
00000070  f2 78 76 d2 00 01 00 00  f8 a7 00 00 03 00 00 00  |�xv�....��......|
00000080  5d 41 59 d8 00 01 00 00  f8 a7 00 00 03 00 00 00  |]AY�....��......|
00000090  2e 9e 7f de 00 01 00 00  f8 a7 00 00 03 00 00 00  |...�....��......|
000000a0  35 d3 43 e4 00 01 00 00  f8 a7 00 00 03 00 00 00  |5�C�....��......|
000000b0  a6 19 52 ea 00 01 00 00  f8 a7 00 00 03 00 00 00  |�.R�....��......|
000000c0  ad 1f 60 f0 00 01 00 00  f8 a7 00 00 03 00 00 00  |�.`�....��......|
000000d0  e3 73 28 f6 00 01 00 00  f8 a7 00 00 03 00 00 00  |�s(�....��......|
000000e0  64 af 3a fc 00 01 00 00  f8 a7 00 00 03 00 00 00  |d�:�....��......|
000000f0  87 c8 27 02 01 01 00 00  f8 a7 00 00 03 00 00 00  |.�'.....��......|
00000100  ab 7f 0e 08 01 01 00 00  f8 a7 00 00 03 00 00 00  |�.......��......|
00000110  a6 71 2a 0e 01 01 00 00  f8 a7 00 00 03 00 00 00  |�q*.....��......|
00000120  be 4f 22 14 01 01 00 00  f8 a7 00 00 03 00 00 00  |�O".....��......|
00000130  da ac f8 19 01 01 00 00  f8 a7 00 00 03 00 00 00  |ڬ�.....��......|
00000140
```
3. Calculating 10 samples with CLI
```bash
sudo python3 ./user/cli/main.py
```

Result
```txt
2025-11-07T21:57:12.021993Z temp=43.0C alert=1
2025-11-07T21:57:12.135602Z temp=43.0C alert=1
2025-11-07T21:57:12.223593Z temp=43.0C alert=1
2025-11-07T21:57:12.321731Z temp=43.0C alert=1
2025-11-07T21:57:12.420708Z temp=43.0C alert=1
2025-11-07T21:57:12.521460Z temp=43.0C alert=1
2025-11-07T21:57:12.623926Z temp=43.0C alert=1
2025-11-07T21:57:12.721406Z temp=43.0C alert=1
2025-11-07T21:57:12.821979Z temp=43.0C alert=1
2025-11-07T21:57:12.922314Z temp=43.0C alert=1
```

## T3 Threshold Event

Setting a threshold slightly below expected temperature:

```bash
echo 42000 > /sys/class/nxp_simtemp/nxp_simtemp/threshold
```
Result 
```txt
2025-11-07T22:13:11.123342Z temp=43.0C alert=0
2025-11-07T22:13:12.122364Z temp=43.0C alert=0
2025-11-07T22:13:13.121529Z temp=43.0C alert=1
2025-11-07T22:13:14.124428Z temp=43.0C alert=1
2025-11-07T22:13:15.121962Z temp=43.0C alert=1
```
## T4 Error Paths

Try invalid sysfs writes:
```bash
echo asd > /sys/class/nxp_simtemp/nxp_simtemp/sampling
```

```txt
bash: echo: write error: Invalid argument
```

Setting extremely fast sampling:

```bash
sudo su
echo 1 > /sys/class/nxp_simtemp/nxp_simtemp/sampling
```

No dead locks occurs

## T5 Concurrency

Start a continuous reader:

```bash
cat /dev/nxp_simtemp > /dev/null
```

2. In another shell, we execute the sysfs attributes

```bash
for i in {1..5000}; do   echo $((RANDOM%1000+1)) > /sys/class/nxp_simtemp/nxp_simtemp/sampling;   echo $((42000+RANDOM%2000)) > /sys/class/nxp_simtemp/nxp_simtemp/threshold;   echo $((RANDOM%3)) > /sys/class/nxp_simtemp/nxp_simtemp/mode; done
```

3. Then unload the module with 
```bash
sudo rmmod nxp_simtemp
```

Result: Unload success cleanly



















