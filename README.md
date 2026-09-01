# NTP Client

A minimal C implementation of an **NTP client** that communicates with an NTP server over UDP, parses NTP packets, and calculates **clock offset** and **round-trip delay**.

### Build

```bash
gcc main.c NTP_packet.c -o ntp_client
```

### Run

```bash
./ntp_client
```
