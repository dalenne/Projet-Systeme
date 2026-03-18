CC = gcc
CCFLAGS ?= -g -Wall -Wextra -std=c17 -D_DEFAULT_SOURCE
SRC = src/erraid/erraid.c src/erraid/task.c src/erraid/readWriteExact.c src/erraid/recup_tache.c src/erraid/exec_task.c src/erraid/exec_option_tasks.c src/erraid/reply.c src/erraid/run.c  src/erraid/recupTimeExitCode.c src/erraid/replyTimeExitcode.c src/erraid/global.c src/erraid/format_tasks.c  src/tadmor/create.c

all : erraid tadmor

erraid : src/erraid/erraid.c
		$(CC) $(CCFLAGS) -I include -o erraid $(SRC) src/tadmor/request.c

tadmor : src/tadmor/tadmor.c
		$(CC) $(CCFLAGS) -I include -o tadmor src/tadmor/tadmor.c src/tadmor/create.c src/tadmor/request.c src/erraid/readWriteExact.c src/erraid/run.c src/erraid/recupTimeExitCode.c src/erraid/replyTimeExitcode.c src/erraid/exec_option_tasks.c src/erraid/reply.c src/tadmor/exec_option.c src/erraid/global.c src/erraid/format_tasks.c src/erraid/recup_tache.c src/erraid/task.c  

clean:
	rm -f erraid tadmor

test : erraid
	bash test.sh