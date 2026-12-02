/* Which C RTL entry points exist? Compile CC/PREFIX=ALL, LINK, read undefined symbols. */
extern int abort();
extern int accept();
extern int atoi();
extern int basename();
extern int bind();
extern int calloc();
extern int chdir();
extern int chmod();
extern int chown();
extern int clearenv();
extern int clock();
extern int clock_gettime();
extern int close();
extern int connect();
extern int daemon();
extern int dirname();
extern int dup2();
extern int endusershell();
extern int execv();
extern int execve();
extern int execvp();
extern int exit();
extern int explicit_bzero();
extern int fclose();
extern int fcntl();
extern int fdopen();
extern int fexecve();
extern int fgetc();
extern int fopen();
extern int fork();
extern int fprintf();
extern int fputs();
extern int free();
extern int freeaddrinfo();
extern int fsync();
extern int fwrite();
extern int gai_strerror();
extern int getaddrinfo();
extern int getenv();
extern int geteuid();
extern int getgid();
extern int getgrnam();
extern int getgrouplist();
extern int getnameinfo();
extern int getpeername();
extern int getpid();
extern int getpwnam();
extern int getpwuid();
extern int getrandom();
extern int getrlimit();
extern int getsockname();
extern int getsockopt();
extern int getspnam();
extern int gettimeofday();
extern int getuid();
extern int getusershell();
extern int initgroups();
extern int ioctl();
extern int kill();
extern int link();
extern int listen();
extern int localtime();
extern int login();
extern int logout();
extern int logwtmp();
extern int malloc();
extern int memchr();
extern int memcmp();
extern int memcpy();
extern int memmove();
extern int memset();
extern int nanosleep();
extern int open();
extern int openlog();
extern int openpty();
extern int pipe();
extern int prctl();
extern int printf();
extern int putenv();
extern int puts();
extern int read();
extern int realloc();
extern int select();
extern int setegid();
extern int seteuid();
extern int setgid();
extern int setresgid();
extern int setrlimit();
extern int setsid();
extern int setsockopt();
extern int setuid();
extern int setusershell();
extern int shutdown();
extern int sigaction();
extern int sigemptyset();
extern int signal();
extern int sleep();
extern int snprintf();
extern int socket();
extern int stat();
extern int strchr();
extern int strcmp();
extern int strerror();
extern int strftime();
extern int strlcat();
extern int strlcpy();
extern int strlen();
extern int strncmp();
extern int strncpy();
extern int strrchr();
extern int strtoul();
extern int syscall();
extern int syslog();
extern int tcgetattr();
extern int tcsetattr();
extern int time();
extern int ttyname();
extern int unlink();
extern int usleep();
extern int vfork();
extern int vsnprintf();
extern int waitpid();
extern int write();
extern int writev();
typedef int (*fp)();
fp tab[] = {
    (fp)abort,
    (fp)accept,
    (fp)atoi,
    (fp)basename,
    (fp)bind,
    (fp)calloc,
    (fp)chdir,
    (fp)chmod,
    (fp)chown,
    (fp)clearenv,
    (fp)clock,
    (fp)clock_gettime,
    (fp)close,
    (fp)connect,
    (fp)daemon,
    (fp)dirname,
    (fp)dup2,
    (fp)endusershell,
    (fp)execv,
    (fp)execve,
    (fp)execvp,
    (fp)exit,
    (fp)explicit_bzero,
    (fp)fclose,
    (fp)fcntl,
    (fp)fdopen,
    (fp)fexecve,
    (fp)fgetc,
    (fp)fopen,
    (fp)fork,
    (fp)fprintf,
    (fp)fputs,
    (fp)free,
    (fp)freeaddrinfo,
    (fp)fsync,
    (fp)fwrite,
    (fp)gai_strerror,
    (fp)getaddrinfo,
    (fp)getenv,
    (fp)geteuid,
    (fp)getgid,
    (fp)getgrnam,
    (fp)getgrouplist,
    (fp)getnameinfo,
    (fp)getpeername,
    (fp)getpid,
    (fp)getpwnam,
    (fp)getpwuid,
    (fp)getrandom,
    (fp)getrlimit,
    (fp)getsockname,
    (fp)getsockopt,
    (fp)getspnam,
    (fp)gettimeofday,
    (fp)getuid,
    (fp)getusershell,
    (fp)initgroups,
    (fp)ioctl,
    (fp)kill,
    (fp)link,
    (fp)listen,
    (fp)localtime,
    (fp)login,
    (fp)logout,
    (fp)logwtmp,
    (fp)malloc,
    (fp)memchr,
    (fp)memcmp,
    (fp)memcpy,
    (fp)memmove,
    (fp)memset,
    (fp)nanosleep,
    (fp)open,
    (fp)openlog,
    (fp)openpty,
    (fp)pipe,
    (fp)prctl,
    (fp)printf,
    (fp)putenv,
    (fp)puts,
    (fp)read,
    (fp)realloc,
    (fp)select,
    (fp)setegid,
    (fp)seteuid,
    (fp)setgid,
    (fp)setresgid,
    (fp)setrlimit,
    (fp)setsid,
    (fp)setsockopt,
    (fp)setuid,
    (fp)setusershell,
    (fp)shutdown,
    (fp)sigaction,
    (fp)sigemptyset,
    (fp)signal,
    (fp)sleep,
    (fp)snprintf,
    (fp)socket,
    (fp)stat,
    (fp)strchr,
    (fp)strcmp,
    (fp)strerror,
    (fp)strftime,
    (fp)strlcat,
    (fp)strlcpy,
    (fp)strlen,
    (fp)strncmp,
    (fp)strncpy,
    (fp)strrchr,
    (fp)strtoul,
    (fp)syscall,
    (fp)syslog,
    (fp)tcgetattr,
    (fp)tcsetattr,
    (fp)time,
    (fp)ttyname,
    (fp)unlink,
    (fp)usleep,
    (fp)vfork,
    (fp)vsnprintf,
    (fp)waitpid,
    (fp)write,
    (fp)writev,
};
int main(void) { return tab[0] != 0; }
