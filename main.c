#include "NTP_packet.h"


int main(void) {
    
    struct ntp_packet packet;
    uint8_t msg[48];

    struct ntp_timestamp sent, arrival;

    if (send_ntp_packet(msg,48,&sent,&arrival) < 0){
        return -1;
    }
    
    
    printf("\n");

    convert_array_to_struct_ntp(msg,&packet,&sent,&arrival);

    //display_ntp_packet_from_struct(&packet);
   
    printf("the time offset is %fs\n",get_time_off_set(&packet));
    
    printf("the round trip offset is %fs\n",get_round_trip_delay(packet));
    
   
    return 0;
}
