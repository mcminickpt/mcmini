#include "transitions/rwlock/MCRWLockReaderLock.h"
#include "mcmini_private.h"
#include "transitions/rwlock/MCRWLockWriterLock.h"
#include <pthread.h>
#include <string.h>
#include <sys/uio.h> /* For process_vm_readv() */

MCTransition *
MCReadRWLockReaderLock(const MCSharedTransition *shmTransition,
                       void *shmData, MCStack *state)
{
  // SEE: src/transitions/rwlock/MCRWLockInit.cpp
  // WAS: auto rwlockInShm = static_cast<MCRWLockShadow *>(shmData);
  auto systemId =
    (MCSystemID)static_cast<MCRWLockShadow *>(shmData)->systemIdentity;
  // rwLock appears to be the analog of rwlockThatExists.
  auto rwLock =
    state->getVisibleObjectWithSystemIdentity<MCRWLock>(systemId);

  bool testIfValidRwlock = false;
  if (rwLock == nullptr) {
    auto newRWLock = std::make_shared<MCRWLock>(
      *static_cast<MCRWLockShadow *>(shmData), MCRWLock::Type::no_preference);
    if (newRWLock->shadow.state == MCRWLockShadow::State::undefined) {
      testIfValidRwlock = true;
    }
    // Then create and register an MCConditionVariable object.
    state->registerVisibleObjectWithSystemIdentity(systemId,
                                                   newRWLock);
    rwLock = newRWLock;
  }

  assert(rwLock != nullptr);

  if (testIfValidRwlock || rwLock->shadow.state ==
                           MCRWLockShadow::State::undefined) {
#ifdef HAS_PROCESS_VM
    pthread_rwlock_t rwlock_initializer = PTHREAD_RWLOCK_INITIALIZER;
    // NOTE:  If PTHREAD_RWLOCK_INITIALIZER was used on a global variable,
    //        the macro is all zeros, and the data segment is all zeros.
    //        So, we can't tell if the initializer was or was not used.
    //          But if a local variable of type pthread_rwlock_t is not
    //        not initialized with PTHREAD_RWLOCK_INITIALIZER, and was
    //        not initialized with pthread_rwlock_init, then this code can
    //        truly catch an error.  pthread_rwlock_rwlock() would return
    //        error "Illegal argument", but only if the user had checked
    //        the return value of pthread_rwloc_rdlock, and then the errno.
    pthread_rwlock_t local_rwlock;
    struct iovec iov_remote_rwlock =
      { .iov_base = systemId, .iov_len = sizeof(rwlock_initializer) };
    struct iovec iov_local_rwlock =
      { .iov_base = &local_rwlock, .iov_len = sizeof(rwlock_initializer) };
    process_vm_readv(trace_pid, &iov_local_rwlock, 1, &iov_remote_rwlock, 1, 0);
    if (memcmp(&local_rwlock,
               &rwlock_initializer, sizeof(rwlock_initializer)) != 0) {
      printf_highlight(HL_DARKRED, "\n*** ERROR (pthread_rwlock_rdlock/traceId: %d): The rwlock\n"
               "***     was never initialized.\n"
               "***   Use pthread_rwloc_init() or PTHREAD_RWLOCK_INITIALIZER.\n"
               "***   Additional McMini traces will not work with this bug.\n"
               "***   McMini is exiting now.\n\n", traceId);
      // No need to patch it with process_vm_writev.  We will stop now.
      mc_stop_model_checking(EXIT_FAILURE);
    }
#endif
    if (rwLock -> shadow.state ==
        MCRWLockShadow::State::undefined) {
      rwLock -> shadow.state = MCRWLockShadow::State::unlocked;
    }
  }

  assert(rwLock -> shadow.state == MCRWLockShadow::State::unlocked);

  MC_REPORT_UNDEFINED_BEHAVIOR_ON_FAIL(
    rwLock != nullptr, "Attempting to lock an uninitialized rw-lock");

  MC_REPORT_UNDEFINED_BEHAVIOR_ON_FAIL(
    !rwLock->isDestroyed(), "Attempting to lock a destroyed rw-lock");

  tid_t threadThatRanId = shmTransition->executor;
  auto threadThatRan    = state->getThreadWithId(threadThatRanId);
  return new MCRWLockReaderLock(threadThatRan, rwLock);
}

std::shared_ptr<MCTransition>
MCRWLockReaderLock::staticCopy() const
{
  auto threadCpy =
    std::static_pointer_cast<MCThread, MCVisibleObject>(
      this->thread->copy());
  auto rwlockCpy =
    std::static_pointer_cast<MCRWLock, MCVisibleObject>(
      this->rwlock->copy());
  return std::make_shared<MCRWLockReaderLock>(threadCpy, rwlockCpy);
}

std::shared_ptr<MCTransition>
MCRWLockReaderLock::dynamicCopyInState(const MCStack *state) const
{
  std::shared_ptr<MCThread> threadInState =
    state->getThreadWithId(thread->tid);
  std::shared_ptr<MCRWLock> liveRWLock =
    state->getObjectWithId<MCRWLock>(rwlock->getObjectId());
  return std::make_shared<MCRWLockReaderLock>(threadInState,
                                              liveRWLock);
}

void
MCRWLockReaderLock::applyToState(MCStack *state)
{
  this->rwlock->reader_lock(this->getThreadId());
}

bool
MCRWLockReaderLock::enabledInState(const MCStack *state) const
{
  return this->rwlock->canAcquireAsReader(this->getThreadId());
}

bool
MCRWLockReaderLock::coenabledWith(const MCTransition *other) const
{
  {
    const MCRWLockReaderLock *maybeReaderLock =
      dynamic_cast<const MCRWLockReaderLock *>(other);
    if (maybeReaderLock) { return true; }
  }

  {
    const MCRWLockWriterLock *maybeWriterLock =
      dynamic_cast<const MCRWLockWriterLock *>(other);
    if (maybeWriterLock) {
      return *maybeWriterLock->rwlock != *this->rwlock;
    }
  }

  return true;
}

bool
MCRWLockReaderLock::dependentWith(const MCTransition *other) const
{
  // Independent with all other reader lock operations
  const MCRWLockReaderLock *maybeRWLockReaderOperation =
    dynamic_cast<const MCRWLockReaderLock *>(other);
  if (maybeRWLockReaderOperation) { return false; }

  const MCRWLockTransition *maybeRWLockOperation =
    dynamic_cast<const MCRWLockTransition *>(other);
  if (maybeRWLockOperation) {
    return *maybeRWLockOperation->rwlock == *this->rwlock;
  }
  return false;
}

MCTransitionUniqueRep
MCRWLockReaderLock::toUniqueRep() const
{
  MCTransitionUniqueRep uniqueRep;
  uniqueRep.typeId = MC_RW_LOCK_READER_LOCK;
  uniqueRep.threadId = this->thread->tid;
  uniqueRep.param.val[0] = countVisibleObjectsOfType(this->rwlock->getObjectId());
  uniqueRep.param.val[1] = UINT_MAX;
  return uniqueRep;
}

void
MCRWLockReaderLock::print() const
{
  printf_highlight(HL_NONE, "thread %lu: pthread_rwlock_rdlock(rwl:%u) (lock)\n",
           this->thread->tid,
           countVisibleObjectsOfType(this->rwlock->getObjectId()));
}
