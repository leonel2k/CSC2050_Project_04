#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/resource.h>
#include <string.h>
#include <sys/wait.h>

//dl request struct
typedef struct {
	char outName[256];
	char url[250];
	char timeout[256];
	int line;
} Request;



void limit_fork(rlim_t max_procs)
{
	struct rlimit rl;
	if (getrlimit(RLIMIT_NPROC, &rl))
	{
		perror("getrlimit");
		exit(-1);
	}
	rl.rlim_cur = max_procs;
	if (setrlimit(RLIMIT_NPROC, &rl))
	{
		perror("setrlimit");
		exit(-1);
	}
}


	
//arguments are: the file name with the download requests and max amount of child processes to use
int main(int argc, char *argv[]) {
	limit_fork(30);	//helper function to limit amount of child proccess
	
	if (argc != 3) {
		printf("must provide at least 2 arguments");
		exit(1);
	}

	char *endptr;
	char *fileName = argv[1];
	int max = strtol(argv[2], &endptr, 10); //maxiumum number of download proccesses


	FILE *fp = fopen(fileName, "r");
	if (fp == NULL) {
		perror("fopen");
		fclose(fp);
		return 1;
	}
	int ch;		 //store charcter
	int i = 0;	 //index for temp
	int j = 0;	 //number of download requests
	int count = 0;	 //keeps track of what type of request is appeneded to struct request
	char temp[256];	 //an arr of characters used to fill words then copy them over to req type
	Request req[50]; //an arr of req
			
	//capture every word
	while (((ch = fgetc(fp)) != EOF) & (j < 50)) {
		if((ch == ' ') & (count == 0)) {
			req[j].line = j;		//update current line request was found
			temp[i] = '\0';			//reset arr of chars temp
			strcpy(req[j].outName, temp);
			count++;			//update type of request we are on
			i = 0;				//reset index for new word
			ch = fgetc(fp);			//move index to skip space or \n
		} else if((ch == ' ') & (count == 1)) {
			temp[i] = '\0';
			strcpy(req[j].url, temp);
			count++;
			i = 0;
			ch = fgetc(fp);
		} else if((ch == '\n') & (count == 1)) { //no timeout provided
			temp[i] = '\0';
			strcpy(req[j].url, temp);
			strcpy(req[j].timeout, "none");
			j++;
			count = 0;
			i = 0;
			ch = fgetc(fp);
			temp[0] = '\0';
		} else if((ch == '\n') & (count == 2)) { //there is a timeout
			temp[i] = '\0';
			strcpy(req[j].timeout, temp);
			j++;
			count = 0;
			i = 0;
			ch = fgetc(fp);
			
		}
		temp[i] = ch;
		i++;
	}
	fclose(fp);

	//if the max amount of process requested is more than the dl request set it max to number of dl requests	
	if(max > j) {
		max = j;
	}	
	
	int running = 0; //children currently running
	int status;
	pid_t done;

		

	for (int k = 0; k < j; k++) {

		//check when child processes are done
		if(running == max) {
			done = wait(&status);
			if(done > 0) {
				if (WIFEXITED(status)) {
					printf("Child proccess: %d exited with status: %d\n", done, WEXITSTATUS(status));
				}
				running--; //update how many children processes are running
			}
		}
		
		//starting child proccess
		pid_t pid = fork();
		if (pid < 0) {
			perror("fork");
			break;
		}
		
		//child process runs
		if (pid == 0) {
			//distingues whether a timout time was requested
			if (strcmp(req[k].timeout, "none") == 0) {
				execlp("curl", "curl", "-o", req[k].outName, "-s", req[k].url, NULL);
				perror("exec");
				exit(1);
			} else {
				execlp("curl", "curl", "-m", req[k].timeout, "-o", req[k].outName, "-s", req[k].url, NULL);
                                perror("exec");
                                exit(1);
			}
		} else {
			printf("process %d processing line #%d\n", pid, k + 1);
		}
		running++;	//update how many children processes are running
	}
	
	//reap children processes
	while((done = wait(&status)) > 0) {
		if (WIFEXITED(status)) {
			int exit_status = WEXITSTATUS(status);
			printf("Child process: %d exited with status: %d\n", done, exit_status);
		}
	}

}

			




