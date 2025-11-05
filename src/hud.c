#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <math.h>
#include <time.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <linux/fb.h>
#include <linux/input.h>

#include "framebuffer.h"

#define MAX_Gauges 20
#define MAX_Buttons 10
#define MAX_Windows 10

typedef struct _GaugeData{
    float value;
};

typedef struct{
    int bc;
    Button btns[MAX_Buttons];
    int (*window_handler)();
}Window;

// Function prototypes
int draw_main();
int draw_menu();

// ENUM

enum WINDOW{
    MAIN,
    MENU
};

// Global variables
struct framebuffer_info fb;

int gc=0;
Gauge gs[MAX_Gauges];

int wndc=2;
Window wnds[MAX_Windows];
volatile Window *current_window;

volatile sig_atomic_t keep_running = 1;


time_t press_cooldown;




// Functions
void sigint_handler(int sig){
    keep_running = 0;
}

int init_gauges(){
    for(int i=0;i<MAX_Gauges;i++){
    	gs[i].dat=malloc(sizeof(Data));
    	if(gs[i].dat==NULL) exit(-1);
    }
    return 0;
}

int read_data(char path[]){
    float value;
    char name[20];
    FILE * datafile=fopen(path,"r");
    if(datafile==NULL)return -1;
    int i=0;
    while(fscanf(datafile,"%s %f",name,&value)==2){
	for(int j=0;j<gc;j++){
	    if(strcmp(gs[j].label,name)==0){
		gs[j].dat->value=value;
	    }
	}
	i++;
    }
    fclose(datafile);
    return i;
}

int read_conf(char path[]){
    int i=0;
    FILE * conf =fopen(path,"r");
    if(conf==NULL)return -1;
    char line[256];
    while (fgets(line, sizeof(line), conf)&&i<MAX_Gauges) {
    	// Skip comments and empty lines
    	if (line[0] == '#' || line[0] == '\n')
        continue;

    	if (sscanf(line, "%s %d %d %d %d %d %d %d %d",
            gs[i].label,
	    &gs[i].gi.center_x,
	    &gs[i].gi.center_y,
	    &gs[i].gi.radius,
            &gs[i].gi.min_value,
            &gs[i].gi.green_end,
            &gs[i].gi.yellow_end,
            &gs[i].gi.max_value,
            &gs[i].gi.tick_count) == 9) {
            i++;
        }
    }

    fclose(conf);
    return i;
}

int draw_time(int x, int y, int sizemod){
	char tim[9];
	struct tm* current_time;
	time_t s=time(NULL)+3600; // Add hour

	current_time=localtime(&s);
	
	sprintf(tim,"%02d:%02d:%02d",current_time->tm_hour,current_time->tm_min,current_time->tm_sec);
	draw_text(fb,x,y,tim,sizemod,0xFFFFFF);
	return 0;
}

int draw_menu(){
	current_window=&wnds[MENU];
	
	draw_button(fb,current_window->btns[1]);
	draw_time(1024-20-64*2,20,2);

        draw_img(fb,1024-90+8,600-90+8,"/home/rajda/imgs/arch_logo32x32.data",2,0x00C0FF);
	return 0;
}

int draw_main(){
	current_window=&wnds[MAIN];
	gc=read_conf("/home/rajda/config/hud/default.conf");
	read_data("/home/rajda/data/telemetry.txt");
	
	for(int i=0;i<gc;i++)
	    draw_gauge(fb,gs[i],gs[i].dat->value);

	for(int i=0;i<current_window->bc;i++)
    	    draw_button(fb,current_window->btns[i]/*,0,0*/);

        draw_img(fb,1024-90+8,600-90+8,"/home/rajda/imgs/arch_logo32x32.data",2,0x00C0FF);
	return 0;
}

void *draw_cycle(){
    fb = fb_init("/dev/fb0");
    hide_cursor();
    init_gauges();
    while(keep_running!=0){
	memset(fb.backbuffer,0,fb.screensize);
	(current_window->window_handler)();
	flip_buffer(fb);
	usleep(50000);
    }
    memset(fb.backbuffer,0,fb.screensize);
    flip_buffer(fb);
    return NULL;

}

int touch_ev(int x, int y){
    if(difftime(time(NULL),press_cooldown)<0.5)
	return 2;
    for(int i=0;i<current_window->bc;i++){
    	if(	x>current_window->btns[i].x&&
		x<(current_window->btns[i].x+current_window->btns[i].w)&&
		y>current_window->btns[i].y&&
		y<(current_window->btns[i].y+current_window->btns[i].h)){
	    press_cooldown=time(NULL);
	    current_window->btns[i].resolve_func();
	    return 0;
	}
    }
    return 1;
}

void *touch_cycle(void *arg) {
    const char *device = "/dev/input/event1";
    int fd;
    fd = open(device, O_RDONLY);
    if (fd == -1) {
        perror("Failed to open input device");
        return NULL;
    }

    struct input_event ev;
    int x = -1, y = -1, touching = 0;

    while (keep_running != 0) {
        // Non-blocking read to allow checking keep_running more frequently
        fd_set set;
        struct timeval timeout;

        FD_ZERO(&set);
        FD_SET(fd, &set);
        timeout.tv_sec = 0;
        timeout.tv_usec = 10000;  // 10ms timeout to regularly check keep_running

        int ret = select(fd + 1, &set, NULL, NULL, &timeout);
        if (ret == -1) {
            perror("select error");
            close(fd);
            return NULL;
        }

        if (ret > 0 && FD_ISSET(fd, &set)) {
            ssize_t bytes = read(fd, &ev, sizeof(struct input_event));
            if (bytes < (ssize_t)sizeof(struct input_event)) {
                perror("Short read");
                close(fd);
                return NULL;
            }

            if (ev.type == EV_ABS) {
                if (ev.code == ABS_MT_POSITION_X || ev.code == ABS_X) {
                    x = ev.value;
                } else if (ev.code == ABS_MT_POSITION_Y || ev.code == ABS_Y) {
                    y = ev.value;
                }
            } else if (ev.type == EV_KEY && ev.code == BTN_TOUCH) {
                touching = ev.value;
            } else if (ev.type == EV_SYN && ev.code == SYN_REPORT) {
                if (touching && x != -1 && y != -1) {
                    touch_ev(x, y);  // Handle the touch event
                    x = y = -1;  // Reset to avoid repeating
                }
            }
        }
    }

    close(fd);
    return NULL;
}

int great_success(){
    printf("Great success\n");
    fflush(stdout);
    return 0;
}

int stop(){
    keep_running=0;
    return 0;
}

int init_windows(){
    Button btn;
    //Super button
    btn.x=1024-90;
    btn.y=600-90;
    btn.w=80;
    btn.h=80;
    btn.color=0x0;

    wnds[MAIN].btns[0]=btn;
    wnds[MAIN].bc=1;
    wnds[MENU]=wnds[MAIN];

    wnds[MAIN].window_handler=draw_main;
    wnds[MAIN].btns[0].resolve_func=draw_menu;
    wnds[MENU].window_handler=draw_menu;
    wnds[MENU].btns[0].resolve_func=draw_main;
    
    //Default menu button
    btn.x=54;
    btn.y=54;
    btn.w=300;
    btn.h=40;
    btn.color=0x333333;
    btn.text_sizemod=4;
    btn.text_color=0xADAAAD;

    wnds[MENU].bc=2;
    wnds[MENU].btns[1]=btn;
    wnds[MENU].btns[1].resolve_func=stop;
    strcpy(wnds[MENU].btns[1].label,"Exit");


    return 0;
}

int main() {
    init_windows();
    current_window=&wnds[MAIN];

    press_cooldown=time(NULL);

    pthread_t thread1, thread2;

    if (signal(SIGINT, sigint_handler) == SIG_ERR) {
        perror("Error setting up signal handler");
        return 1;
    }


    if(pthread_create(&thread1, NULL, draw_cycle, NULL)!=0){
    	perror("Failed to create thread 1");
	return 1;
    }
    if(pthread_create(&thread2, NULL, touch_cycle, NULL)!=0){
    	perror("Failed to create thread 2");
	return 1;
    }

    pthread_detach(thread2);
    pthread_join(thread1, NULL);
    return 0;
}
