#ifndef _USERIO_H_
#define _USERIO_H_

struct emp
{
	char id[16];
	char emp_id[16];
	char name[32];
	char date[16];
	int status;
	char in_time[16];
	char out_time[16];
	int total_Time;
	struct emp *next;
};

/* uart.c*/
int read_buf(char *,int);

/*csv_file.c*/
void read_file(const char*buf);
struct emp*load_csv(void);
void print_data(struct emp* head);
struct emp *search_card(struct emp *head, const char *id);
int calc_work_minutes(const char *in_time, const char *out_time);
struct emp *search_emp_id(struct emp *head, const char *emp_id);

/*help_fun.c*/
void save_csv(struct emp *head);
char userscan(struct emp *head,const char *buf);
struct emp *insert_sorted(struct emp *head, struct emp *node);
struct emp *admin(struct emp *head,int fd, const char *admin_id);
#endif

