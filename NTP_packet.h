#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define NTP_UNIX_EPOCH_OFFSET_SECONDS 2208988800UL
#define NTP_FRACTION_DIVISOR 4294967296.0

struct ntp_timestamp {

    uint32_t seconds;
    uint32_t fraction;
};


struct ntp_packet {

    uint8_t leap_indicator:2;
    uint8_t version_number:3;
    uint8_t mode:3;

    uint8_t stratum;
    uint8_t poll;
    uint8_t precision;


    uint32_t root_delay;
    uint32_t root_dispersion;
    uint32_t reference_id;
    
    struct ntp_timestamp reference_timestamp;

    struct ntp_timestamp origin_timestamp; 
    struct ntp_timestamp destination_timestamp; //client side 

    struct ntp_timestamp receive_timestamp ;
    struct ntp_timestamp transmit_timestamp;
};


int get_ntp_timestamp(struct ntp_timestamp *ntp_time ){

    struct timespec host_time;

    if ( clock_gettime(CLOCK_REALTIME, &host_time) == -1){
        return -1;
    }

    ntp_time->seconds = host_time.tv_sec + NTP_UNIX_EPOCH_OFFSET_SECONDS;
    
    ntp_time->fraction = (uint32_t)((double)host_time.tv_nsec * (double)( 1LL << 32) * 1.0e-9);
    
    return 0;

}

// buffer should be 48 bytes
int write_ntp_packet_wire_format(uint8_t *buff){

    memset(buff,0,48);

    buff[0] = buff[0] | 3; // mode
    buff[0] = buff[0] | (4 << 3); //version_number
    buff[0] = buff[0] | (3 << 6); //leap_indecator


    // Since buff is zero , only origin timestamp needs to be modifed.

    //buff[1] = 0; //stratum
    //buff[2] = 0; //poll
    //buff[3] = 0; //precision

   //*((uint32_t *)( buff + 4) ) = 0; //root delay
   //*((uint32_t *)( buff + 8) ) = 0; //root_dispersion
   //*((uint32_t *)( buff + 12) ) = 0; //reference id
    
    
   
   //*((uint64_t *)( buff + 16) ) = 0; //reference Timestamp
   //*((uint64_t *)( buff + 24) ) = 0; //origin Timestamp
   //*((uint64_t *)( buff + 32) ) = 0; //receive Timestamp

   //*((uint32_t *)( buff + 40) ) = 0; //Transmit Timestamp

   //*((uint32_t *)( buff + 44) ) = 0; //Transmit Timestamp
    
   struct ntp_timestamp ntp_timestap_origin;

   if( get_ntp_timestamp(&ntp_timestap_origin) == -1){
        return -1;
   }

   uint32_t seconds = htonl(ntp_timestap_origin.seconds);
   uint32_t fraction = htonl(ntp_timestap_origin.fraction);

   memcpy(buff + 24, &seconds,4); // set origin time seconds
   memcpy(buff + 28, &fraction,4); // set origin time fraction

}

// sends a packet to a server and record the time of sending the packet and arrival of replay.
int send_ntp_packet(uint8_t *buffer, size_t buffer_size, struct ntp_timestamp  *sent, struct ntp_timestamp *received){
    
    if (!buffer || !sent || !received) {
        return -1;
    }

    if( buffer_size != 48){
        return -1;
    }

    int sockfd;
    struct sockaddr_in server_addr;
    uint8_t msg[48];
    socklen_t addr_len = sizeof(server_addr);

    memset(msg,0,48);
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0 ){
        return -1;
    }

    // Set up server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(123);

    //set up the ip
    if (inet_pton(AF_INET, "216.239.35.0", &server_addr.sin_addr) <= 0) {
        perror("inet_pton");
        close(sockfd);
        return 1;
    }

    //send the msg
    
    if (write_ntp_packet_wire_format(msg) == -1){
        close(sockfd);
        return -1;
    }

    sendto(sockfd, msg, 48, 0,(struct sockaddr *)&server_addr, addr_len);

    int n = recvfrom(sockfd, buffer, buffer_size, 0,(struct sockaddr *)&server_addr, &addr_len);
    
    //get arrival time
    if (get_ntp_timestamp(received) == -1){
        close(sockfd);
        return -1;
    }

    if(n != 48){
        close(sockfd);
        return -1;
    }
    
    //assign sent time
    
    memcpy(&(sent->seconds),msg + 24,4);
    sent->seconds = ntohl(sent->seconds);

    memcpy(&(sent->fraction),msg + 28,4);
    sent->fraction = ntohl(sent->fraction);

    return n;
}


void convert_array_to_struct_ntp(uint8_t *msg, struct ntp_packet *packet,struct ntp_timestamp  *sent, struct ntp_timestamp *recvied){

         
        packet->mode = msg[0] & 0x07;
        packet->version_number = (msg[0] & 0x38) >> 3;
        packet->leap_indicator = (msg[0] & 0xc0) >> 6;

        memcpy(&(packet->stratum),msg + 1,1);
        memcpy(&(packet->poll),msg + 2,1);
        memcpy(&(packet->precision),msg + 3,1);

        memcpy(&(packet->root_delay),msg + 4,4);
        packet->root_delay = ntohl(packet->root_delay);

        memcpy(&(packet->root_dispersion),msg + 8,4);
        packet->root_dispersion = ntohl(packet->root_dispersion);

        memcpy(&(packet->reference_id),msg + 12,4);
        packet->reference_id = ntohl(packet->reference_id);

        //Reference timestamp
        memcpy(&(packet->reference_timestamp.seconds),msg + 16,4);
        packet->reference_timestamp.seconds = ntohl(packet->reference_timestamp.seconds);

        memcpy(&(packet->reference_timestamp.fraction),msg + 20,4);
        packet->reference_timestamp.fraction = ntohl(packet->reference_timestamp.fraction);

        //Origin Timestamp

        packet->origin_timestamp.seconds = sent->seconds;
        packet->origin_timestamp.fraction = sent->fraction;
        //memcpy(&(packet->origin_timestamp.seconds),msg + 24,4);
        //packet->origin_timestamp.seconds = ntohl(packet->origin_timestamp.seconds);

        //memcpy(&(packet->origin_timestamp.fraction),msg + 28,4);
        //packet->origin_timestamp.fraction = ntohl(packet->origin_timestamp.fraction);


        //time when client recevid the data


        //destination timestamp
        packet->destination_timestamp.seconds = recvied->seconds;
        packet->destination_timestamp.fraction = recvied->fraction;

         // 
        memcpy(&(packet->receive_timestamp.seconds),msg + 32,4);
        packet->receive_timestamp.seconds = ntohl(packet->receive_timestamp.seconds);

        memcpy(&(packet->receive_timestamp.fraction),msg + 36,4);
        packet->receive_timestamp.fraction = ntohl(packet->receive_timestamp.fraction);

        //Transmit Timestamp

        memcpy(&(packet->transmit_timestamp.seconds),msg + 40,4);
        packet->transmit_timestamp.seconds = ntohl(packet->transmit_timestamp.seconds);

        memcpy(&(packet->transmit_timestamp.fraction),msg + 44,4);
        packet->transmit_timestamp.fraction = ntohl(packet->transmit_timestamp.fraction);

}

void display_ntp_packet_from_struct(struct ntp_packet *packet){

    
    puts("\n---------------------------------------------"); 
    printf("leap_indicator : %x\n", packet->leap_indicator);
    printf("version_number : %x\n", packet->version_number);
    printf("mode : %x\n", packet->mode);

    printf("stratum : %x\n", packet->stratum);

    printf("poll : %x\n", packet->poll);

    printf("precision : %x\n", packet->precision);

    printf("root delay : %x\n", packet->root_delay);

    printf("root_dispersion : %x\n", packet->root_dispersion);

    printf("reference_id : %x\n", packet->reference_id);

    puts("\n---------------------------------------------"); 

    printf("reference_timestamp.seconds : %x\n",packet->reference_timestamp.seconds);
    printf("reference_timestamp.fraction : %u\n\n",packet->reference_timestamp.fraction);

    printf("origin_timestamp.seconds : %x\n",packet->origin_timestamp.seconds);
    printf("origin_timestamp.fraction : %u\n\n",packet->origin_timestamp.fraction);

    printf("destination_timestamp.seconds : %x\n",packet->destination_timestamp.seconds);
    printf("destination_timestamp.fraction : %u\n\n",packet->destination_timestamp.fraction);

    printf("receive_timestamp.seconds : %x\n",packet->receive_timestamp.seconds);
    printf("receive_timestamp.fraction : %u\n\n",packet->receive_timestamp.fraction);

    printf("transmit_timestamp.seconds : %x\n",packet->transmit_timestamp.seconds);
    printf("transmit_timestamp.fraction : %u\n\n",packet->transmit_timestamp.fraction);
}


static inline double ntp_timestamp_to_seconds( struct ntp_timestamp *timestamp) {
    return (double)timestamp->seconds + 
           ((double)timestamp->fraction / NTP_FRACTION_DIVISOR);
}


double get_time_off_set( struct ntp_packet *packet){


    double T1 = ntp_timestamp_to_seconds(&packet->origin_timestamp);
    double T2 = ntp_timestamp_to_seconds(&packet->receive_timestamp);
    double T3 = ntp_timestamp_to_seconds(&packet->transmit_timestamp);
    double T4 = ntp_timestamp_to_seconds(&packet->destination_timestamp);

    return ((T2 - T1) + (T3 - T4)) / 2.0;

}

double get_round_trip_delay(struct ntp_packet packet){
    double T1 = packet.destination_timestamp.seconds - packet.origin_timestamp.seconds;
    double T2 = packet.transmit_timestamp.seconds - packet.receive_timestamp.seconds;
    return T1-T2;
}