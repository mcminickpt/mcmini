#include "transitions/misc/MCGlobalVariableWrite.h"
#include "mcmini_private.h"  /* For printf_highlight(HL_NONE, ) */

MCTransition *
MCReadGlobalWrite(const MCSharedTransition *shmTransition,
                  void *shmStart, MCStack *state)
{
  auto data = *(MCGlobalVariableWriteData *)shmStart;
  auto threadThatRan =
    state->getThreadWithId(shmTransition->executor);
  auto globalVariable =
    state->getVisibleObjectWithSystemIdentity<MCGlobalVariable>(
      data.addr);

  /* New global variable */
  if (globalVariable == nullptr) {
    globalVariable = std::make_shared<MCGlobalVariable>(data.addr, data.varName);
    state->registerVisibleObjectWithSystemIdentity(data.addr,
                                                   globalVariable);
  }

  return new MCGlobalVariableWrite(threadThatRan, globalVariable,
                                   data.value);
}

std::shared_ptr<MCTransition>
MCGlobalVariableWrite::staticCopy() const
{
  auto threadCpy =
    std::static_pointer_cast<MCThread, MCVisibleObject>(
      this->thread->copy());
  auto globalCpy =
    std::static_pointer_cast<MCGlobalVariable, MCVisibleObject>(
      this->global->copy());
  return std::make_shared<MCGlobalVariableWrite>(threadCpy, globalCpy,
                                                 this->writeValue);
}

std::shared_ptr<MCTransition>
MCGlobalVariableWrite::dynamicCopyInState(const MCStack *state) const
{
  std::shared_ptr<MCThread> threadInState =
    state->getThreadWithId(thread->tid);
  auto globalInState =
    state->getObjectWithId<MCGlobalVariable>(global->getObjectId());
  // TODO: Verify if copying the value directly instead of storing
  // with the associated object is correct
  return std::make_shared<MCGlobalVariableWrite>(
    threadInState, globalInState, this->writeValue);
}

void
MCGlobalVariableWrite::applyToState(MCStack *)
{
  this->global->val = this->writeValue;
}

bool
MCGlobalVariableWrite::coenabledWith(const MCTransition *) const
{
  return true; /* Co-enabled with anything else */
}

bool
MCGlobalVariableWrite::dependentWith(
  const MCTransition *transition) const
{
  const MCGlobalVariableTransition *maybeGlobalVariableAccess =
    dynamic_cast<const MCGlobalVariableTransition *>(transition);
  if (maybeGlobalVariableAccess != nullptr) {
    return *this->global == *maybeGlobalVariableAccess->global;
  }
  return false;
}

bool
MCGlobalVariableWrite::isRacingWith(
  const MCTransition *transition) const
{
  const MCGlobalVariableTransition *maybeGlobalVariableAccess =
    dynamic_cast<const MCGlobalVariableTransition *>(transition);
  if (maybeGlobalVariableAccess != nullptr) {
    return *this->global == *maybeGlobalVariableAccess->global;
  }
  return false;
}

MCTransitionUniqueRep
MCGlobalVariableWrite::toUniqueRep() const
{
  MCTransitionUniqueRep uniqueRep;
  uniqueRep.typeId = MC_GLOBAL_VARIABLE_WRITE;
  uniqueRep.threadId = this->thread->tid;
  uniqueRep.param.addr = this->global->addr;
  return uniqueRep;
}

void
MCGlobalVariableWrite::print() const
{
  printf_highlight(HL_NONE, "thread %lu: WRITE (%s = %lu)\n", this->thread->tid,
           this->global->varName, this->writeValue);
}
