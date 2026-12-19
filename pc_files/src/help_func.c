#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include<strings.h>
#include "userio.h"
#include "uart.h"
static void read_line(char *buf, int size)
{
    if (fgets(buf, size, stdin) != NULL)
    {
        buf[strcspn(buf, "\r\n")] = '\0';
    }
}

void save_csv(struct emp *head)
{
    FILE *fp = fopen("attendsw.tmp", "w");
    if (fp == NULL)
    {
        perror("save_csv");
        return;
    }

    fprintf(fp, "CardID,EmpID,Name,Date,Status,In-Time,Out-Time,Total-Time\n");

    struct emp *curr = head;
    while (curr != NULL)
    {
        fprintf(fp, "%s,%s,%s,%s,%d,%s,%s,%02dh %02dm\n",
                curr->id,
		curr->emp_id,
                curr->name,
                curr->date,
                curr->status,
                curr->in_time,
                curr->out_time,
                curr->total_Time / 60,
                curr->total_Time % 60);
        curr = curr->next;
    }

    fclose(fp);
    rename("attendsw.tmp", "attendsw.csv");
}

char userscan(struct emp *head, const char *buf)
{
    char id[16],date[16], time_str[16];

    if (sscanf(buf, "%*c%15s %15s %15s", id, date, time_str) != 3)
    {
        printf("Error in frame\n");
        return 'N';
    }

    struct emp *curr = search_card(head, id);
    if (curr == NULL)
    {
        printf("Card not found: %s\n", id);
        return 'N';
    }

    if (curr->status == 0)
    {
        if (strcmp(curr->date, date) != 0)
        {
            strcpy(curr->date, date);
            curr->total_Time = 0;
        }
        strcpy(curr->in_time, time_str);
        strcpy(curr->out_time, "--:--:--");
        curr->status = 1;

        save_csv(head);
        printf("[IN]  %s (%s | %s) at %s\n", curr->name,curr->emp_id, curr->id, time_str);
        return 'I';
    }
    else
    {
        strcpy(curr->out_time, time_str);
        int mins = calc_work_minutes(curr->in_time,curr->out_time);
        curr->total_Time += mins;
        curr->status = 0;

        save_csv(head);
        printf("[OUT] %s (%s | %s ) at %s | Total: %02dh %02dm\n",
               curr->name,curr->emp_id, curr->id, time_str,
               curr->total_Time / 60, curr->total_Time % 60);
        return 'O';
    }
}

static int compare_emp(const struct emp *a,struct emp *b)
{
	int name_cmp = strcasecmp(a->name,b->name);
	if(name_cmp != 0)
	{
		return name_cmp;
	}
	return strcmp(a->id,b->id);
}

struct emp *insert_sorted(struct emp *head, struct emp *node)
{
    if (head == NULL || compare_emp(node, head) < 0)
    {
        node->next = head;
        return node;
    }

    struct emp *curr = head;
    while (curr->next != NULL && compare_emp(curr->next, node) < 0)
    {
        curr = curr->next;
    }
    node->next = curr->next;
    curr->next = node;
    return head;
}

static struct emp *unlink_node(struct emp *head, const char *id, struct emp **removed)
{
    struct emp *curr = head;
    struct emp *prev = NULL;
    *removed = NULL;

    while (curr != NULL && strcmp(curr->id, id) != 0)
    {
        prev = curr;
        curr = curr->next;
    }

    if (curr == NULL)
    {
        return head;
    }

    if (prev == NULL)
        head = curr->next;
    else
        prev->next = curr->next;

    curr->next = NULL;
    *removed = curr;
    return head;
}
static int scan_card_from_mc(int fd, char *out_id)
{
    char rx_buf[64];
    serialFlush(fd);
    serialPutchar(fd, 'S');
    printf("Tap RFID card on the reader...\n");

    if (read_buf(rx_buf, fd) && rx_buf[0] == 'S')
    {
        strncpy(out_id, rx_buf + 1, 15);
        out_id[15] = '\0';
        printf("Scanned Card ID: %s\n", out_id);
        return 1;
    }
    printf("Error: Invalid scan frame from controller.\n");
    return 0;
}

struct emp *admin(struct emp *head,int fd,const char *admin_id)
{
    char ch;
    char buf[32];

    while (1)
    {
        printf("\n----- Admin Mode -----\n");
        printf("a. add user\n");
        printf("d. delete user\n");
        printf("e. edit user\n");
        printf("x. exit menu\n");
        printf("Enter the choice: ");

        read_line(buf, sizeof(buf));
        ch = buf[0];

        switch (ch)
        {
            case 'a':
            case 'A':
            {
                char id[16],emp_id[16],name[32];
                if(!scan_card_from_mc(fd,id)) break;

                if(strcmp(id,admin_id) == 0){
                    printf("Error: Cannot Enroll Admin card as Employee!\n");
                       break;
                   }

                if (strlen(id) == 0 || search_card(head, id) != NULL)
                {
                    printf("Error: Empty or duplicate Card ID.\n");
                    break;
                }

		printf("Enter Employee ID(eg EMP001): ");
		read_line(emp_id,sizeof(emp_id));
		if(strlen(emp_id) == 0 || search_emp_id(head,emp_id) != NULL)
		{
			printf("Error: Empty or duplicate Employee ID.\n");
			break;
		}

                printf("Enter Employee Name: ");
                read_line(name, sizeof(name));
                if (strlen(name) == 0) strcpy(name, "Employee");

                struct emp *node = (struct emp *)malloc(sizeof(struct emp));
                if (node == NULL)
                {
                    perror("malloc");
                    break;
                }
                memset(node, 0, sizeof(struct emp));
                strcpy(node->id, id);
		strcpy(node->emp_id,emp_id);
                strcpy(node->name, name);
                strcpy(node->date, "--/--/----");
                node->status = 0;
                strcpy(node->in_time, "--:--:--");
                strcpy(node->out_time, "--:--:--");
                node->total_Time = 0;
                node->next = NULL;

                head = insert_sorted(head, node);
                save_csv(head);
                printf("Added: %s (%s | card: %s)\n", node->name,node->emp_id, node->id);
                break;
            }

            case 'd':
            case 'D':
            {
                char id[16];
                struct emp *target = NULL;

                printf("Enter Card ID to delete: ");
                read_line(id, sizeof(id));

                head = unlink_node(head, id, &target);
                if (target == NULL)
                {
                    printf("Card ID not found.\n");
                    break;
                }

                printf("Deleted: %s (%s)\n", target->name, target->id);
                free(target);
                save_csv(head);
                break;
            }

            case 'e':
            case 'E':
            {
                char id[16], new_name[32];

                printf("Enter Card ID to edit: ");
                read_line(id, sizeof(id));

                struct emp *target = search_card(head, id);
                if (target == NULL)
                {
                    printf("Card ID not found.\n");
                    break;
                }

                printf("Current Name: %s | Enter new name: ", target->name);
                read_line(new_name, sizeof(new_name));
                if (strlen(new_name) > 0)
                {
		    struct emp *moved = NULL;
		    head = unlink_node(head,id,&moved);
                    strcpy(moved->name, new_name);
		    head = insert_sorted(head,moved);
                    save_csv(head);
                    printf("Updated: %s (%s)\n", target->name, target->id);
                }
                break;
            }

            case 'x':
            case 'X':
            {
                printf("Exiting Admin Mode...\n");
                return head;
            }

            default:
            {
                printf("Invalid choice. Enter a, d, e, or x.\n");
                break;
            }
        }
    }
}
