#include <pthread.h>
#include <errno.h>

/* POSIX thread operations return zero on success, or an error number. */
typedef void *(*ThreadFn)(void *);

struct Thread {
    pthread_t id;
    bool active;
};

impl Thread {
    static inline int start(Thread *self, ThreadFn function, void *argument) {
        int error;
        if (!self || !function || self->active) return EINVAL;
        error = pthread_create(&self->id, NULL, function, argument);
        if (!error) self->active = true;
        return error;
    }

    static inline int join(Thread *self, void **result) {
        int error;
        if (!self || !self->active) return EINVAL;
        error = pthread_join(self->id, result);
        if (!error) self->active = false;
        return error;
    }

    static inline int detach(Thread *self) {
        int error;
        if (!self || !self->active) return EINVAL;
        error = pthread_detach(self->id);
        if (!error) self->active = false;
        return error;
    }
}

struct Mutex {
    pthread_mutex_t native;
};

impl Mutex {
    static inline int init(Mutex *self) {
        if (!self) return EINVAL;
        return pthread_mutex_init(&self->native, NULL);
    }

    static inline int lock(Mutex *self) {
        if (!self) return EINVAL;
        return pthread_mutex_lock(&self->native);
    }

    static inline int unlock(Mutex *self) {
        if (!self) return EINVAL;
        return pthread_mutex_unlock(&self->native);
    }

    static inline int destroy(Mutex *self) {
        if (!self) return EINVAL;
        return pthread_mutex_destroy(&self->native);
    }
}
