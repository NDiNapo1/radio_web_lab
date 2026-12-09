/* udpstreamer.c - send continuous UDP packets to a given address
 * Usage: udpstreamer <address> [-t]
 * Including the -t option will cause the program to send a sample sinusoidal waveform for testing purposes.
 */

#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include <sys/mman.h> 
#include <fcntl.h> 

#define PORT 25344
#define COMPLEX_SAMPLES_PER_PACKET 256
#define SAMPLES_PER_PACKET (COMPLEX_SAMPLES_PER_PACKET * 2)
#define BYTES_PER_PACKET (SAMPLES_PER_PACKET * 2 + 4)
#define DELAY_FOR_SEND 5240

#define AMPLITUDE 1000
#define FREQUENCY 5000
#define SAMPLE_RATE 48828

#define FIFO_RDFR_OFFSET 6
#define FIFO_RDFO_OFFSET 7
#define FIFO_RDFD_OFFSET 8
#define FIFO_RLR_OFFSET 9
#define FIFO_PERIPH_ADDRESS 0x43c10000

// the below code uses a device called /dev/mem to get a pointer to a physical
// address.  We will use this pointer to read/write the custom peripheral
volatile unsigned int * get_a_pointer(unsigned int phys_addr)
{
	int mem_fd = open("/dev/mem", O_RDWR | O_SYNC); 
	void *map_base = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, phys_addr); 
	volatile unsigned int *radio_base = (volatile unsigned int *)map_base; 
	return (radio_base);
}

int main(int argc, char *argv[])
{
    // Check for correct number of arguments
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "ERROR: Usage: %s <address> [-t]\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    
    // Configure the destination address structure
    struct sockaddr_in dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin_family = AF_INET;
    dest.sin_port = htons(PORT); // Convert port to network byte order

    // Validate and convert string IP to binary format
    const char *ip = argv[1];
    if (inet_pton(AF_INET, ip, &(dest.sin_addr)) != 1) {
        fprintf(stderr, "ERROR: Invalid IP address: %s\n", ip);
        exit(EXIT_FAILURE);
    }

    // Check for -t modifier
    bool test_mode = false; //change to false in final design to enable toggle of test mode
    if (argc == 3) {
        if (strcmp(argv[2], "-t") == 0) {
            test_mode = true;
        }
        else {
            fprintf(stderr, "ERROR: Invalid argument modifier: %s\n", argv[2]);
            exit(EXIT_FAILURE);
        }
    }

    // Create a UDP Socket
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        fprintf(stderr, "Socket creation failed\n");
        exit(EXIT_FAILURE);
    }

    // Send packets to UDP
    uint8_t buf[BYTES_PER_PACKET];
    uint32_t *counter_ptr = (uint32_t *)buf;      // bytes 0-3
    uint32_t *sample_ptr = (uint32_t *)(buf + 4); // bytes 4 -1027
	
	uint32_t packet_count = 0;
	volatile unsigned int *my_fifo = get_a_pointer(FIFO_PERIPH_ADDRESS);
	*(my_fifo+FIFO_RDFR_OFFSET) = 0x000000A5; // reset FIFO to clear it
	int fifo_data;
	int fifo_len;
	
    while (true) {

        *counter_ptr = packet_count;

        if (test_mode == true) {
            for (int i2 = 0; i2 < COMPLEX_SAMPLES_PER_PACKET; i2++){
                double phase = 2 * M_PI * (i2 + (double)packet_count * COMPLEX_SAMPLES_PER_PACKET) * FREQUENCY / SAMPLE_RATE;
                int16_t i_data = (int16_t)lround(AMPLITUDE * sin(phase));
                int16_t q_data = (int16_t)lround(-AMPLITUDE * cos(phase));
                sample_ptr[i2] = ((uint32_t)(uint16_t)q_data << 16) | (uint16_t)i_data;
            }
        }
        else {
			int i2 = 0;
			while(i2 < COMPLEX_SAMPLES_PER_PACKET){
				if(*(my_fifo+FIFO_RDFO_OFFSET) > 0){
					fifo_len = *(my_fifo+FIFO_RLR_OFFSET);
					fifo_data = *(my_fifo+FIFO_RDFD_OFFSET);
					sample_ptr[i2] = (uint32_t)fifo_data;
					i2 += 1;
				}
			}
        }

        ssize_t bytes_sent = sendto(sock, buf, BYTES_PER_PACKET, 0, (struct sockaddr *)&dest, sizeof(dest));
        if (bytes_sent != BYTES_PER_PACKET) {
            fprintf(stderr, "ERROR: Only sent %zu bytes out of %zu\n", bytes_sent, BYTES_PER_PACKET);
            close(sock);
            exit(EXIT_FAILURE);
        }
        
		if (test_mode) {
			usleep (DELAY_FOR_SEND);
		}
		
		packet_count += 1;
        
    }

    // Close Socket and send completion confirmation
    close(sock);
    return EXIT_SUCCESS;
}