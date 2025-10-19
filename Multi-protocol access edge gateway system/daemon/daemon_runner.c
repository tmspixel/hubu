#include "daemon_runner.h"
#include "daemon_process.h"
#include "thirdparty/log.c/log.h"
#include <sys/wait.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <assert.h>
#include <sys/reboot.h>

static SubProcess subprocess[2];
static int is_running = 1;

static int crush_count = 0;

void daemon_runner_close(int sig)
{
    assert(sig == SIGTERM);
    is_running = 0;
}

int daemon_runner_run()
{
    if (daemon(0, 1) < 0)
    {
        log_error("daemon error");
        exit(EXIT_FAILURE);
    }//"将当前进程转变为守护进程，切换工作目录到根目录，
    //但保持标准输入输出不变"

    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);
    // 现在进程无法从终端读取输入，也无法向终端输出
    // 只能通过日志文件、网络socket等方式通信

    open("/dev/null", O_RDWR);
    open(LOG_FILE, O_RDWR | O_CREAT, 0644);
    open(LOG_FILE, O_RDWR | O_CREAT, 0644);


    daemon_process_init(subprocess, "app");
    daemon_process_init(subprocess + 1, "ota");
    daemon_process_start(subprocess);
    daemon_process_start(subprocess + 1);

    signal(SIGTERM, daemon_runner_close);

    while (is_running)
    {
        pid_t pid = waitpid(-1, NULL, WNOHANG);
        if (pid < 0)
        {
            log_warn("waitpid error");
            continue;
        }

        if (pid == 0)
        {
            // 等待100ms开启下一次检查
            usleep(100000);
            continue;
        }

        crush_count++;

        if (crush_count > 10)
        {
            log_error("crush count %d", crush_count);
            // 这一版本的二进制不是很稳定
            int fd = open("/tmp/gateway.error", O_RDWR | O_CREAT, 0644);
            close(fd);

            // reboot(RB_AUTOBOOT);
        }

        for (int i = 0; i < 2; i++)//检测哪个进程退出
        {
            if (pid == subprocess[i].pid)
            {
                log_warn("subprocess %s exit, restarting...", subprocess->name);
                daemon_process_start(subprocess + i);
            }
        }
    }
    for (int i = 0; i < 2; i++)
    {
        daemon_process_stop(subprocess + i);
    }
    return 0;
}
/*
waitpid(-1, ...);  // 等待任何子进程   waitpid(-1, NULL, ...);  // 不关心退出状态
waitpid(-1, NULL, WNOHANG);  // 非阻塞方式


// 返回值分析：
if (pid > 0) {
    // 有子进程退出，pid是退出的子进程ID
    log_info("子进程 %d 已退出", pid);
} 
else if (pid == 0) {
    // 没有子进程退出，但子进程还在运行
    log_debug("没有子进程退出，继续运行");
}
else if (pid == -1) {
    // 错误发生 或 没有子进程
    if (errno == ECHILD) {
        log_info("没有需要等待的子进程");
    } else {
        log_error("waitpid错误: %s", strerror(errno));
    }
}


*/