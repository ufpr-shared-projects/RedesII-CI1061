#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>

#include "timer.h"

#define TICK_MS 1000
#define TICK_INTERVAL 1
#define NOERROR 0
#define ERROR -1
#define IRQ_TIMER 1

// para os sinais
static struct sigaction action;

// para o timer
static timer_t timer;
static struct itimerspec delay;
static struct sigevent sigev;

int systime = 0;
int time_to_live = 0;

int hw_irq_handle(int irq, void (*handle)(int))
{
    if (irq < 1)
        return (ERROR);

    if ((irq + SIGRTMIN) >= SIGRTMAX)
        return (ERROR);

    if (!handle)
        return (ERROR);

    // registra a ação para o sinal indicado
    action.sa_handler = handle;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_NODEFER | SA_RESTART;
    if (sigaction(irq + SIGRTMIN, &action, 0) < 0)
    {
        perror("IRQ:");
        abort();
    }
    return (NOERROR);
}

void hw_irq_enable(int enable)
{
    sigset_t mask;

    if (enable)
        sigemptyset(&mask);
    else
        sigfillset(&mask);

    sigprocmask(SIG_SETMASK, &mask, NULL);
}

int hw_timer(int first, int next)
{
    if (first < 0 || next < 0)
        return (ERROR);

    // cria o timer
    sigev.sigev_notify = SIGEV_SIGNAL;
    sigev.sigev_signo = IRQ_TIMER + SIGRTMIN;
    if (timer_create(CLOCK_REALTIME, &sigev, &timer) == -1)
    {
        perror("TIMER:");
        abort();
    }

    // configura o timer POSIX (first/next em milissegundos)
    delay.it_value.tv_sec = first / 1000;
    delay.it_value.tv_nsec = (first % 1000) * 1000000;
    delay.it_interval.tv_sec = next / 1000;
    delay.it_interval.tv_nsec = (next % 1000) * 1000000;

    // arma o timer POSIX
    if (timer_settime(timer, 0, &delay, NULL) == -1)
    {
        perror("TIMER:");
        abort();
    }
    return (NOERROR);
}

void interrupt_service_routine(int signo) {
    (void) signo;

    systime += TICK_INTERVAL;

    if (systime >= time_to_live)
        exit(0);
}

void time_init(int client_time) {
    time_to_live = client_time;
    hw_irq_handle(IRQ_TIMER, interrupt_service_routine);
    hw_timer(TICK_MS, TICK_MS);
}
