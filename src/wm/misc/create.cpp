#include "create.h"

#include "../app.h"

namespace hevake {
namespace washing_machine {

tbox::main::Module* Create(tbox::main::Context &ctx)
{
  return new App(ctx);
}

}
}