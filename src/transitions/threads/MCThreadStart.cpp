#include "transitions/threads/MCThreadStart.h"
#include "mcmini_private.h"  /* For printf_highlight(HL_NONE, ) */

MCTransition *
MCReadThreadStart(const MCSharedTransition *shmTransition,
                  void *shmData, MCStack *programState)
{
  // Should never be called
  MC_FATAL();
}

std::shared_ptr<MCTransition>
MCThreadStart::staticCopy() const
{
  // INVARIANT: Target and the thread itself are the same
  auto threadCpy =
    std::static_pointer_cast<MCThread, MCVisibleObject>(
      this->thread->copy());
  return std::make_shared<MCThreadStart>(threadCpy);
}

std::shared_ptr<MCTransition>
MCThreadStart::dynamicCopyInState(const MCStack *state) const
{
  // INVARIANT: Target and the thread itself are the same
  std::shared_ptr<MCThread> threadInState =
    state->getThreadWithId(thread->tid);
  return std::make_shared<MCThreadStart>(threadInState);
}

void
MCThreadStart::applyToState(MCStack *)
{
  this->thread->spawn();
}

void
MCThreadStart::unapplyToState(MCStack *state)
{
  this->thread->despawn();
}

bool
MCThreadStart::isReversibleInState(const MCStack *state) const
{
  return false;
}

bool
MCThreadStart::coenabledWith(const MCTransition *transition) const
{
  if (this->thread->tid == transition->getThreadId()) {
    return false;
  }

  // Technically, if the other transition is *never* enabled,
  // we could return false here. Such a transition is hard to
  // imagine though...
  return true;
}

bool
MCThreadStart::dependentWith(const MCTransition *transition) const
{
  return this->thread->tid == transition->getThreadId();
}

MCTransitionUniqueRep
MCThreadStart::toUniqueRep() const
{
  MCTransitionUniqueRep uniqueRep;
  uniqueRep.typeId = MC_THREAD_START;
  uniqueRep.threadId = this->thread->tid;
  uniqueRep.param.val[0] = UINT_MAX;
  uniqueRep.param.val[1] = UINT_MAX;
  return uniqueRep;
}

void
MCThreadStart::print() const
{
  printf_highlight(HL_NONE, "thread %lu: starts\n", this->thread->tid);
}

bool
MCThreadStart::countsAgainstThreadExecutionDepth() const
{
  return false;
}
