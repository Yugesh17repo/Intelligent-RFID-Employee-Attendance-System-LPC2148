/*main.c: Very simple program to test the serial port. Expects the port to be looped back to itself */


#include<errno.h>
#include<stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
#include "uart.h"
#include"userio.h"
#define max_len 64

int read_buf(char *buf,int fd);

int main ()
{
	int fd ;
	char buf[max_len];
	puts("Opening serial port\n");

	if ((fd = serialOpen ("/dev/ttyUSB0",9600)) < 0)
	{

		fprintf (stderr, "Unable to open serial device: %s\n", strerror (errno)) ;
		return 1 ;
	}
	serialFlush(fd);
	printf("serial port is opened\n");

	struct emp *ptr = load_csv();
	print_data(ptr);


	while(1)
	{
		if(read_buf(buf,fd))
		{
			printf("Rx:%s\n",buf);

			if(buf[0] == 'U')
			{
				char rply = userscan(ptr,buf);
				serialPutchar(fd,rply);
			}
			else if(buf[0] == 'A')
			{
				char admin_id[16];
				strncpy(admin_id,buf+1,15);
				admin_id[15] = '\0';

				serialPutchar(fd,'A');
				ptr = admin(ptr,fd,admin_id);
				serialPutchar(fd,'E');
				print_data(ptr);
			}
			else 
			{
				serialPutchar(fd,'N');
			}
		}
	}
	serialClose(fd);
	return 0;
}



int read_buf(char *buf,int fd)
{
	int i= 0;
	int ch = 0;
	while(i < (max_len-1))
	{
		if((ch = serialGetchar(fd)) <= 0) continue;
		else if(ch != '\r'&& ch != '\n')
		{
			if(ch == '$'){
				buf[i] = '\0';
				return 1;
			}
			buf[i++] = (char)ch;
		}
	}

	return 0;
}
