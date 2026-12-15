/* Minimal PID 1 for a throwaway KVM guest: run the probe, power off. */
#include <stdio.h>
#include <unistd.h>
#include <sys/reboot.h>
#include <sys/wait.h>
int main(void)
{
	pid_t p = fork();
	if (p == 0) {
		execl("/cpuid_free_probe", "cpuid_free_probe", (char *)0);
		perror("execl");
		_exit(127);
	}
	int st;
	waitpid(p, &st, 0);
	printf("PROBE-EXIT %d\n", WIFEXITED(st) ? WEXITSTATUS(st) : -1);
	fflush(stdout);
	sync();
	reboot(RB_POWER_OFF);
	return 0;
}
