#include "XAssets/Util/UUID.h"

#include <uuid/uuid.h>

namespace xassets {
namespace util {
void UUID::GetUUID(string &guid) {
  guid.clear();
  uuid_t uu;
  int i;
  uuid_generate(uu);

  char buf[3] = {0};
  for (i = 0; i < 16; i++) {
    sprintf(buf, "%02x", uu[i]);
    guid.append(buf, 2);
  }
}

}  // namespace util
}  // namespace xassets