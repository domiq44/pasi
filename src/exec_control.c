/**
 * @file exec_control.c
 * @brief Thread worker d'exécution pas à pas et synchronisation (SRP :
 * uniquement le contrôle thread/gate, aucun ncurses, aucune UI).
 * @details Le worker boucle sur step_one() ; le gate (hook
 * App.step_gate) le gare devant chaque instruction et attend un jeton.
 * La saisie Lire remonte au thread appelant via need_input/input_buf :
 * le worker ne touche jamais le terminal.
 */
#include "../include/exec_control.h"
#include "../include/vm.h"
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct ExecControl
{
  App* app;
  pthread_t thread;
  int thread_started;
  pthread_mutex_t mutex;
  pthread_cond_t cmd_cond;
  pthread_cond_t state_cond;
  int parked;
  int done;
  int shutdown;
  int tokens;
  int park_seq;
  int need_input;
  int input_ready;
  int input_ok;
  char input_name[128];
  char input_buf[MAX_STR];
};

static struct timespec make_deadline(int timeout_ms)
{
  struct timespec deadline;
  clock_gettime(CLOCK_MONOTONIC, &deadline);
  deadline.tv_sec += timeout_ms / 1000;
  deadline.tv_nsec += (long) (timeout_ms % 1000) * 1000000L;
  if (deadline.tv_nsec >= 1000000000L)
  {
    deadline.tv_nsec -= 1000000000L;
    deadline.tv_sec++;
  }
  return deadline;
}

static int exec_gate(void* ctx)
{
  ExecControl* ctl = ctx;
  pthread_mutex_lock(&ctl->mutex);
  ctl->parked = 1;
  ctl->park_seq++;
  pthread_cond_broadcast(&ctl->state_cond);
  while (!ctl->shutdown && ctl->tokens <= 0)
  {
    pthread_cond_wait(&ctl->cmd_cond, &ctl->mutex);
  }
  ctl->parked = 0;
  if (ctl->tokens > 0)
  {
    ctl->tokens--;
  }
  int aborted = ctl->shutdown;
  pthread_mutex_unlock(&ctl->mutex);
  return !aborted;
}

static int exec_read_line(void* ctx, const char* var_name, char* buf, int buf_size)
{
  ExecControl* ctl = ctx;
  pthread_mutex_lock(&ctl->mutex);
  ctl->need_input = 1;
  snprintf(ctl->input_name, sizeof(ctl->input_name), "%s", var_name ? var_name : "");
  pthread_cond_broadcast(&ctl->state_cond);
  while (!ctl->input_ready && !ctl->shutdown)
  {
    pthread_cond_wait(&ctl->cmd_cond, &ctl->mutex);
  }
  ctl->need_input = 0;
  int read_ok = ctl->input_ready && ctl->input_ok && !ctl->shutdown;
  if (read_ok)
  {
    snprintf(buf, (size_t) buf_size, "%s", ctl->input_buf);
  }
  ctl->input_ready = 0;
  pthread_mutex_unlock(&ctl->mutex);
  return read_ok;
}

static void* exec_worker_main(void* arg)
{
  ExecControl* ctl = arg;
  App* app = ctl->app;
  while (app->running)
  {
    if (!step_one(app))
    {
      break;
    }
  }
  pthread_mutex_lock(&ctl->mutex);
  ctl->done = 1;
  ctl->parked = 1;
  pthread_cond_broadcast(&ctl->state_cond);
  pthread_mutex_unlock(&ctl->mutex);
  return NULL;
}

ExecControl* exec_control_create(App* app)
{
  ExecControl* ctl = calloc(1, sizeof(ExecControl));
  if (!ctl)
  {
    return NULL;
  }
  ctl->app = app;
  pthread_mutex_init(&ctl->mutex, NULL);
  pthread_condattr_t attr;
  pthread_condattr_init(&attr);
  pthread_condattr_setclock(&attr, CLOCK_MONOTONIC);
  pthread_cond_init(&ctl->cmd_cond, &attr);
  pthread_cond_init(&ctl->state_cond, &attr);
  pthread_condattr_destroy(&attr);
  return ctl;
}

void exec_control_destroy(ExecControl* ctl)
{
  if (!ctl)
  {
    return;
  }
  exec_control_stop(ctl);
  pthread_mutex_destroy(&ctl->mutex);
  pthread_cond_destroy(&ctl->cmd_cond);
  pthread_cond_destroy(&ctl->state_cond);
  free(ctl);
}

void exec_control_start(ExecControl* ctl)
{
  if (!ctl)
  {
    return;
  }
  pthread_mutex_lock(&ctl->mutex);
  if (ctl->thread_started)
  {
    pthread_mutex_unlock(&ctl->mutex);
    return;
  }
  ctl->shutdown = 0;
  ctl->done = 0;
  ctl->parked = 0;
  ctl->tokens = 0;
  ctl->need_input = 0;
  ctl->input_ready = 0;
  ctl->input_ok = 0;
  ctl->app->step_gate = exec_gate;
  ctl->app->step_gate_ctx = ctl;
  ctl->app->read_line = exec_read_line;
  ctl->app->read_ctx = ctl;
  int created = pthread_create(&ctl->thread, NULL, exec_worker_main, ctl) == 0;
  ctl->thread_started = created;
  if (!created)
  {
    ctl->done = 1;
    ctl->parked = 1;
    ctl->app->step_gate = NULL;
    ctl->app->step_gate_ctx = NULL;
  }
  pthread_mutex_unlock(&ctl->mutex);
}

void exec_control_stop(ExecControl* ctl)
{
  if (!ctl)
  {
    return;
  }
  pthread_mutex_lock(&ctl->mutex);
  ctl->shutdown = 1;
  pthread_cond_broadcast(&ctl->cmd_cond);
  pthread_cond_broadcast(&ctl->state_cond);
  pthread_mutex_unlock(&ctl->mutex);
  if (ctl->thread_started)
  {
    pthread_join(ctl->thread, NULL);
    ctl->thread_started = 0;
  }
  pthread_mutex_lock(&ctl->mutex);
  ctl->done = 1;
  ctl->parked = 1;
  ctl->need_input = 0;
  pthread_cond_broadcast(&ctl->state_cond);
  pthread_mutex_unlock(&ctl->mutex);
}

int exec_control_wait_parked(ExecControl* ctl, int timeout_ms)
{
  if (!ctl)
  {
    return 0;
  }
  struct timespec deadline = make_deadline(timeout_ms);
  pthread_mutex_lock(&ctl->mutex);
  while (!ctl->parked && !ctl->done)
  {
    if (pthread_cond_timedwait(&ctl->state_cond, &ctl->mutex, &deadline) == ETIMEDOUT)
    {
      break;
    }
  }
  int reached = ctl->parked || ctl->done;
  pthread_mutex_unlock(&ctl->mutex);
  return reached;
}

int exec_control_park_seq(ExecControl* ctl)
{
  if (!ctl)
  {
    return 0;
  }
  pthread_mutex_lock(&ctl->mutex);
  int seq = ctl->park_seq;
  pthread_mutex_unlock(&ctl->mutex);
  return seq;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters) */
int exec_control_wait_parked_since(ExecControl* ctl, int seen_seq, int timeout_ms)
{
  if (!ctl)
  {
    return -1;
  }
  struct timespec deadline = make_deadline(timeout_ms);
  pthread_mutex_lock(&ctl->mutex);
  while (ctl->park_seq == seen_seq && !ctl->done)
  {
    if (pthread_cond_timedwait(&ctl->state_cond, &ctl->mutex, &deadline) == ETIMEDOUT)
    {
      break;
    }
  }
  int result = (ctl->park_seq != seen_seq || ctl->done) ? ctl->park_seq : -1;
  pthread_mutex_unlock(&ctl->mutex);
  return result;
}

int exec_control_is_parked(ExecControl* ctl)
{
  if (!ctl)
  {
    return 1;
  }
  pthread_mutex_lock(&ctl->mutex);
  int parked = ctl->parked || ctl->done;
  pthread_mutex_unlock(&ctl->mutex);
  return parked;
}

int exec_control_is_done(ExecControl* ctl)
{
  if (!ctl)
  {
    return 1;
  }
  pthread_mutex_lock(&ctl->mutex);
  int done = ctl->done;
  pthread_mutex_unlock(&ctl->mutex);
  return done;
}

void exec_control_grant_step(ExecControl* ctl)
{
  if (!ctl)
  {
    return;
  }
  pthread_mutex_lock(&ctl->mutex);
  ctl->tokens++;
  pthread_cond_broadcast(&ctl->cmd_cond);
  pthread_mutex_unlock(&ctl->mutex);
}

void exec_control_discard_tokens(ExecControl* ctl)
{
  if (!ctl)
  {
    return;
  }
  pthread_mutex_lock(&ctl->mutex);
  ctl->tokens = 0;
  pthread_mutex_unlock(&ctl->mutex);
}

int exec_control_take_input_request(ExecControl* ctl, char* name_out, size_t name_size)
{
  if (!ctl)
  {
    return 0;
  }
  pthread_mutex_lock(&ctl->mutex);
  int pending = ctl->need_input;
  if (pending && name_out && name_size > 0)
  {
    snprintf(name_out, name_size, "%s", ctl->input_name);
  }
  pthread_mutex_unlock(&ctl->mutex);
  return pending;
}

void exec_control_provide_input(ExecControl* ctl, const char* text, int input_ok)
{
  if (!ctl)
  {
    return;
  }
  pthread_mutex_lock(&ctl->mutex);
  snprintf(ctl->input_buf, sizeof(ctl->input_buf), "%s", input_ok && text ? text : "");
  ctl->input_ok = input_ok;
  ctl->input_ready = 1;
  pthread_cond_broadcast(&ctl->cmd_cond);
  pthread_mutex_unlock(&ctl->mutex);
}
