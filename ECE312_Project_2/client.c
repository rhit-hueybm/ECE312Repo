/************* UDP CLIENT CODE *******************/

#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#define SERVER "137.112.38.47"
#define MESSAGE "Hello"
#define PORT 2526
#define BUFSIZE 1024

uint16_t check_checksum(char message[BUFSIZE], int length){ //Check Sum check Funciton
    
    uint32_t sum = 0;
    uint16_t part = 0;

    for(int i = 0; i < (length)/2; i++){
        memcpy(&part, message + i*2, 2);
        sum += part;
        if(sum > 0xFFFF){
            sum -= 0x10000; //Sub largest number
            sum += 0x0001;  //Wrap back to beginning
        }
    }
    part = sum;
    return part;
}


uint16_t create_checksum(char message[BUFSIZE], int length){ //Finds checksum for a message of total length 
    
    uint32_t sum = 0;
    uint16_t part = 0;

    for(int i = 0; i < (length-2)/2; i++){
        memcpy(&part, message + i*2, 2);
        sum += part;
        if(sum > 0xFFFF){
            sum -= 0x10000; //Sub largest number
            sum += 0x0001;  //Wrap back to beginning
        }
    }
    part = sum;
    part = 0xFFFF - part;
    return part;
}

int parse_received_msg(char message[BUFSIZE], int nBytes){
    uint8_t version;
    uint16_t srcPort;
    uint16_t dstPort;
    uint16_t length_type;
    uint8_t length;
    uint8_t type;
    uint8_t zero_padded;
    uint16_t checksum;

    memcpy(&version, message, 1);
    memcpy(&srcPort, message+1, 2);
    memcpy(&dstPort, message+3, 2);
    memcpy(&length_type, message+5, 2);
    length = length_type & 0x0FFF;
    type = (length_type & 0xFFFF) >> 12;

    char* payload = malloc(length); //Reserve Payload size

    if(length % 2 == 0){    // Is the message zero padded?
        zero_padded = 1;
    }else{
        zero_padded = 0;
    }

     // If zero padded start at 64 else 56
    memcpy(payload, message + 7 + zero_padded, length);
    // Same with checksum 
    memcpy(&checksum, message + 7 + zero_padded + length, 2);

    // printf("TOTAL LENGTH: %d\n", nBytes);
    // printf("RHP version: %d\n", version);
    // printf("Src Port: %d (0x%x)\n", srcPort,srcPort);
    // printf("Dst Port: %d (0x%x)\n", dstPort,dstPort);
    // // printf("length_type_16b: %d (0x%x)\n", length_type,length_type);
    // printf("length: %d (0x%x)\n", length,length);
    // printf("type: %d (0x%x)\n", type,type);
    // printf("zero padded: %d\n", zero_padded);
    // printf("payload: %s\n", payload);
    // printf("checksum: %x\n", checksum);
    // // memcpy(&checksum, buffer+nBytes-2, 2);
    // printf("(chk for checksum, should be same) -> %x\n",checksum);
    // printf("checksum: %x\n",check_checksum(message,nBytes));
    // printf("Create CheckSum: %x (should be same)\n",create_checksum(message,nBytes));

    printf("Message Received: %s\n",payload);
    printf("RHP version: %d\n", version);
    printf("RHP type: %d (0x%x)\n",type,type);
    printf("Communication ID: %d (0x%x)\n",srcPort,srcPort);
    printf("length: %d (0x%x)\n",length,length);
    printf("checksum: 0x%x\n",checksum);
    printf("checksum: 0x%x\n",check_checksum(message,nBytes));

    
    free(payload);  //Need to free b/c of malloc
    if(check_checksum(message,nBytes) == 0xffff){
        printf("checksum passed\n");
        return 0;
    }else{
        printf("checksum failed\n");
        return -1;
    }
}



int main() {
    int clientSocket, nBytes;
    char buffer[BUFSIZE];
    struct sockaddr_in clientAddr, serverAddr;

    /*Create UDP socket*/
    if ((clientSocket = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("cannot create socket");
        return 0;
    }

    /* Bind to an arbitrary return address.
     * Because this is the client side, we don't care about the address 
     * since no application will initiate communication here - it will 
     * just send responses 
     * INADDR_ANY is the IP address and 0 is the port (allow OS to select port) 
     * htonl converts a long integer (e.g. address) to a network representation 
     * htons converts a short integer (e.g. port) to a network representation */
    memset((char *) &clientAddr, 0, sizeof (clientAddr));
    clientAddr.sin_family = AF_INET;
    clientAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    clientAddr.sin_port = htons(0);

    if (bind(clientSocket, (struct sockaddr *) &clientAddr, sizeof (clientAddr)) < 0) {
        perror("bind failed");
        return 0;
    }

    /* Configure settings in server address struct */
    memset((char*) &serverAddr, 0, sizeof (serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = inet_addr(SERVER);
    memset(serverAddr.sin_zero, '\0', sizeof serverAddr.sin_zero);






    uint8_t version = 12;
    uint16_t srcPort = 7908;
    uint16_t dstPort = 0x1874;   // FOR CONTROL Message
    // uint16_t dstPort = 0xECE;    // FOR RHMP Message
    uint8_t type = 0;       // change number for diffrent server responce
    uint8_t length = strlen(MESSAGE);
    uint8_t zero_padded;
    uint8_t zeroPad = 0x00;
    uint16_t length_type;
    uint32_t checksum;

    if(length % 2 == 0){    // Is the message zero padded?
        printf("zeropadding %d!!!\n", length);
        zero_padded = 1;

    }else{
        printf("not padding %d!!!\n",length);
        zero_padded = 0;
    }

    length_type = type << 12;
    length_type += length;

    memcpy(buffer, &version, 1);
    memcpy(buffer+1, &srcPort, 2);
    memcpy(buffer+3, &dstPort, 2);
    memcpy(buffer+5, &length_type, 2);
    if(zero_padded == 1){
        memcpy(buffer+7, &zeroPad, 1);
    }
    memcpy(buffer+7+zero_padded, MESSAGE, length);

    checksum = create_checksum(buffer,7+zero_padded+length+2);

    memcpy(buffer+7+zero_padded+length, &checksum, 2);





    nBytes = length + 9 + zero_padded;
    parse_received_msg(buffer,nBytes);
    printf("\n\n");






    /* send a message to the server */
    if (sendto(clientSocket, buffer, nBytes, 0,
            (struct sockaddr *) &serverAddr, sizeof (serverAddr)) < 0) {
        perror("sendto failed");
        return 0;
    }


    /* Receive message from server */
    nBytes = recvfrom(clientSocket, buffer, BUFSIZE, 0, NULL, NULL);
    parse_received_msg(buffer,nBytes);


    close(clientSocket);

    return 0;

}