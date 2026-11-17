#include <tbox/main/main.h>

#include "wm/misc/create.h"

namespace tbox {
namespace main {

void RegisterApps(Module &apps, Context &ctx)
{
  apps.add(hevake::washing_machine::Create(ctx));
}

std::string GetAppDescribe()
{
  return "Washing machine simulator: HMI + Spine + Brain";
}

void GetAppVersion(int &major, int &minor, int &rev, int &build)
{
  major = 1;
  minor = 0;
  rev = 0;
  build = 0;
}

}
}