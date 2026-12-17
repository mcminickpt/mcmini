#include "transitions/misc/MCGlobalVariableRead.h"
#include "transitions/misc/MCGlobalVariableWrite.h"
#include "mcmini_private.h"  /* For printf_highlight(HL_NONE, ) */

MCTransition *
MCReadGlobalRead(const MCSharedTransition *shmTransition,
                 void *shmStart, MCStack *state)
{
  auto data = *(MCGlobalVariableReadData *)shmStart;
  auto threadThatRan =
    state->getThreadWithId(shmTransition->executor);
  auto globalVariable =
    state->getVisibleObjectWithSystemIdentity<MCGlobalVariable>(data.addr);

  /* New global variable */
  if (globalVariable == nullptr) {
    globalVariable = std::make_shared<MCGlobalVariable>(data.addr, data.varName);
    state->registerVisibleObjectWithSystemIdentity(data.addr,
                                                   globalVariable);
  }

  return new MCGlobalVariableRead(threadThatRan, globalVariable);
}

std::shared_ptr<MCTransition>
MCGlobalVariableRead::staticCopy() const
{
  auto threadCpy =
    std::static_pointer_cast<MCThread, MCVisibleObject>(
      this->thread->copy());
  auto globalCpy =
    std::static_pointer_cast<MCGlobalVariable, MCVisibleObject>(
      this->global->copy());
  return std::make_shared<MCGlobalVariableRead>(threadCpy, globalCpy);
}

std::shared_ptr<MCTransition>
MCGlobalVariableRead::dynamicCopyInState(const MCStack *state) const
{
  std::shared_ptr<MCThread> threadInState =
    state->getThreadWithId(thread->tid);
  auto globalInState =
    state->getObjectWithId<MCGlobalVariable>(global->getObjectId());
  return std::make_shared<MCGlobalVariableRead>(threadInState,
                                                globalInState);
}

bool
MCGlobalVariableRead::coenabledWith(const MCTransition *) const
{
  return true; /* Co-enabled with anything else */
}

bool
MCGlobalVariableRead::dependentWith(
  const MCTransition *transition) const
{
  const MCGlobalVariableWrite *maybeGlobalVariableWrite =
    dynamic_cast<const MCGlobalVariableWrite *>(transition);
  if (maybeGlobalVariableWrite != nullptr) {
    return *this->global == *maybeGlobalVariableWrite->global;
  }
  return false;
}

bool
MCGlobalVariableRead::isRacingWith(
  const MCTransition *transition) const
{
  const MCGlobalVariableWrite *maybeGlobalVariableWrite =
    dynamic_cast<const MCGlobalVariableWrite *>(transition);
  if (maybeGlobalVariableWrite != nullptr) {
    return *this->global == *maybeGlobalVariableWrite->global;
  }
  return false;
}

MCTransitionUniqueRep
MCGlobalVariableRead::toUniqueRep() const
{
  MCTransitionUniqueRep uniqueRep;
  uniqueRep.typeId = MC_GLOBAL_VARIABLE_READ;
  uniqueRep.threadId = this->thread->tid;
  uniqueRep.param.addr = this->global->addr;
  return uniqueRep;
}

void
MCGlobalVariableRead::print() const
{
  printf_highlight(HL_NONE, "thread %lu: READ (%s) [val=%lu]\n", this->thread->tid,
           this->global->varName, this->global->val);
}
