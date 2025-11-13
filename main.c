#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
// Include headers for your protocol handlers
#include "ethernet.h"
#include "arp.h"
#include "ip.h"
#include "icmp.h"
#include "tcp.h"
#include "tuntap.h"

int main() {
    char buffer[2048];
    int len;

    // 1. Initialize the TUN/TAP virtual network interface.
    // This function would configure the device (e.g., "tap0") and
    // assign it an IP address like 10.0.0.5.
    int tap_fd = tun_alloc("tap0");
    if (tap_fd < 0) {
        perror("Failed to create TUN/TAP device");
        return 1;
    }

    // 2. Initialize your protocol handlers (e.g., ARP cache).
    arp_init();
    tcp_init();

    printf("User-space TCP/IP stack running on tap0...\n");

    // 3. The Main Loop: Read frames, process them, repeat.
    while (1) {
        // Read a raw Ethernet frame from the virtual network card
        len = read(tap_fd, buffer, sizeof(buffer));
        if (len < 0) {
            perror("Failed to read from TUN/TAP device");
            break;
        }

        // --- Packet Processing Starts Here ---

        // 4. Pass the raw buffer to the Ethernet layer handler.
        // This function will parse the Ethernet header and determine the
        // protocol type (e.g., ARP or IP).
        ethernet_handle_frame(tap_fd, buffer, len);
    }

    close(tap_fd);
    return 0;
}


// --- In ethernet.c ---
void ethernet_handle_frame(int tap_fd, char* frame, int len) {
    // Cast the buffer to an Ethernet header struct
    struct eth_header *hdr = (struct eth_header *)frame;
    
    // Check the EtherType field (in network byte order)
    switch (ntohs(hdr->ethertype)) {
        case ETHERTYPE_IP:
            // If it's an IP packet, pass it to the IP handler
            ip_handle_packet(tap_fd, frame, len);
            break;
        case ETHERTYPE_ARP:
            // If it's an ARP packet, pass it to the ARP handler
            arp_handle_packet(tap_fd, frame, len);
            break;
        default:
            // Drop unknown packet types
            break;
    }
}

// --- In ip.c ---
void ip_handle_packet(int tap_fd, char* frame, int len) {
    // Parse the IP header
    struct ip_header *hdr = (struct ip_header *)(frame + sizeof(struct eth_header));

    switch (hdr->protocol) {
        case IP_PROTOCOL_ICMP:
            icmp_handle_packet(tap_fd, frame, len);
            break;
        case IP_PROTOCOL_TCP:
            tcp_handle_packet(tap_fd, frame, len);
            break;
        // ... and so on for UDP, etc.
    }
}

/*
You would then continue to implement the logic for each protocol:
- icmp.c: Would check if it's an ICMP Echo Request, and if so, construct and send an Echo Reply.
- arp.c: Would handle ARP requests for its IP, update its ARP cache, and send replies.
- tcp.c: The most complex part. It would need to manage a state machine for each connection (LISTEN, SYN_RCVD, ESTABLISHED, etc.), handle sequence numbers, and manage acknowledgements.
*/