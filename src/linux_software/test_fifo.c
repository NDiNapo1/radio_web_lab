#include <stdio.h>
#include <sys/mman.h> 
#include <fcntl.h> 
#include <unistd.h>
#include <time.h>

#define RADIO_TUNER_FAKE_ADC_PINC_OFFSET 0
#define RADIO_TUNER_TUNER_PINC_OFFSET 1
#define RADIO_ENABLE_CONTROL_REG_OFFSET 2
#define RADIO_TUNER_TIMER_REG_OFFSET 3
#define RADIO_PERIPH_ADDRESS 0x43c00000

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

void radioTuner_tuneRadio(volatile unsigned int *ptrToRadio, float tune_frequency)
{
	float pinc = (-1.0*tune_frequency)*(float)(1<<27)/125.0e6;
	*(ptrToRadio+RADIO_TUNER_TUNER_PINC_OFFSET)=(int)pinc;
}

void radioTuner_setAdcFreq(volatile unsigned int* ptrToRadio, float freq)
{
	float pinc = freq*(float)(1<<27)/125.0e6;
	*(ptrToRadio+RADIO_TUNER_FAKE_ADC_PINC_OFFSET) = (int)pinc;
}

int main()
{
    setbuf(stdout, NULL);                       // send each line immediately
    printf("Content-type: text/html\n\n");      // header, then the mandatory blank line
    printf("<pre>\n");
	printf("Lab 11 M2 N. DiNapoli\n");
    
    // first, get a pointer to the peripheral base address using /dev/mem and the function mmaps
    volatile unsigned int *my_periph = get_a_pointer(RADIO_PERIPH_ADDRESS);	
    *(my_periph+RADIO_ENABLE_CONTROL_REG_OFFSET) = 1; // make sure radio isn't in reset
    printf("Tuning Radio to 30MHz\n");
    radioTuner_tuneRadio(my_periph,30000000);
    printf("Playing Tune at near 30MHz\r\n");
    radioTuner_setAdcFreq(my_periph,30001000);

    int word_count = 0;
    volatile unsigned int *my_fifo = get_a_pointer(FIFO_PERIPH_ADDRESS);
    *(my_fifo+FIFO_RDFR_OFFSET) = 0x000000A5; // reset FIFO to clear it
    int trash_can;

    printf("Reading 10 seconds worth of data now\n");
	struct timespec t0, t1;
	clock_gettime(CLOCK_MONOTONIC, &t0);
    while(word_count < 480000){
        if(*(my_fifo+FIFO_RDFO_OFFSET) > 0){
            trash_can = *(my_fifo+FIFO_RLR_OFFSET);
            trash_can = *(my_fifo+FIFO_RDFD_OFFSET);
            word_count += 1;
        }
    }
	clock_gettime(CLOCK_MONOTONIC, &t1);
    printf("Finished!\n");
	radioTuner_tuneRadio(my_periph,30000000);
    printf("Turning off the tune\n");
    radioTuner_setAdcFreq(my_periph,00000000);
	
	double time = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;
	printf("Read %d words in %.3f s\n", word_count, time);
	printf("</pre>\n");
    return 0;
}
