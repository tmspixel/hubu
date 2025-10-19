#if !defined(__DAEMON_RUNNER_H__)
#define __DAEMON_RUNNER_H__

#define LOG_FILE "/var/log/gateway.log"

int daemon_runner_run();

#endif // __DAEMON_RUNNER_H__

/*
第二个文件是实现守护进程运行的代码逻辑
首先调用初始化和启动进程的接口,然后使用while循环调用waitpid非阻塞
式的等待子进程退出,根据waitpid的返回值判断子进程的运行状态
pid > 0 有子进程退出  pid == 0 没有子进程退出 pid == -1 错误发生 或 没有子进程
在有子进程退出的地方检查哪个进程退出然后重启子进程
*/
