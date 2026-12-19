#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include"userio.h"

struct emp*load_csv(void)
{
	int hur = 0,min= 0;
	FILE *fd = fopen("attendsw.csv","r");
	if(fd == NULL)
	{
		perror("FILE");
		return 0;
	}
	char buf[256];
	struct emp *head = NULL;

	if(fgets(buf,sizeof(buf),fd)== NULL){
		printf("file is empty");
		fclose(fd);
		return NULL;
	}

	while(fgets(buf,sizeof(buf),fd)!= NULL)
	{
		struct emp *node = (struct emp*)malloc(sizeof(struct emp));
		if(node == NULL)
		{
			perror("malloc");
			fclose(fd);
			return head;
		}
		int count = sscanf(buf,"%15[^,],%15[^,],%31[^,],%15[^,],%d,%15[^,],%15[^,],%dh %dm",       node->id,
			node->emp_id,
			node->name,
			node->date,
			&node->status,
			node->in_time,
			node->out_time,
			&hur,&min);
		node->next = NULL;
		if(count != 9)
		{
			free(node);
			continue;
		}
		node->total_Time = ((hur*60)+min);
		head = insert_sorted(head,node);
	}
	fclose(fd);
	return head;
}


void print_data(struct emp* head)
{
	if(head == NULL)
	{
		printf("\n[INFO] NO employee records found\n");
		return;
	}
	int count = 0;
	printf("\n");
	printf("%-10s %-8s %-16s %-10s %-6s %-8s %-8s %-8s\n","CARD ID","EMP ID","NAME","DATE","STATUS","IN TIME","OUT TIME","TOTAL");
	struct emp *curr = head;
	while(curr != NULL)
	{
		printf("%-10s %-8s %-16.16s %-10s %-6s %-8s %-8s %02dh %02dm\n",
				curr->id,
				curr->emp_id,
				curr->name,
				curr->date,
				curr->status?"IN":"Out",
				curr->in_time,
				curr->out_time,
				curr->total_Time/60,
				curr->total_Time % 60);
		curr = curr->next;
		count++;
	}
	printf("---------------------------------------------------------------------------------\n");
	printf("Total Employees: %d\n\n",count);
}


int calc_work_minutes(const char *in_time,const char* out_time)
{
    int ih = 0, im = 0, is = 0;
    int oh = 0, om = 0, os = 0;

    if (sscanf(in_time,  "%d:%d:%d", &ih, &im, &is) != 3) return 0;
    if (sscanf(out_time, "%d:%d:%d", &oh, &om, &os) != 3) return 0;

    int diff = (oh * 60 + om) - (ih * 60 + im);
    if (diff < 0)
    {
                    diff += 1440; /* Overnight shift crossing midnight */
    }
    return diff;
}


struct emp *search_card(struct emp *head, const char *id)
{
    struct emp *curr = head;
    while (curr != NULL)
    {
        if (strcmp(curr->id, id) == 0)
        {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

struct emp *search_emp_id(struct emp *head, const char *emp_id)
{
    struct emp *curr = head;
    while (curr != NULL)
    {
        if (strcmp(curr->emp_id, emp_id) == 0)
        {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}
