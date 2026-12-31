#include "storage.h"

#include <Preferences.h>

namespace storage {

static Preferences prefs;
static bool open = false;
static const char kKey[] = "save";

bool begin() {
  open = prefs.begin("baron", false);
  return open;
}

bool load(baron::SaveData& out) {
  if (!open || !prefs.isKey(kKey)) return false;
  uint8_t bytes[baron::kSaveBytes];
  if (prefs.getBytesLength(kKey) != sizeof(bytes)) return false;
  return baron::decodeSave(bytes, prefs.getBytes(kKey, bytes, sizeof(bytes)), out);
}

bool store(const baron::SaveData& s) {
  uint8_t bytes[baron::kSaveBytes];
  baron::encodeSave(s, bytes);
  return open && prefs.putBytes(kKey, bytes, sizeof(bytes)) == sizeof(bytes);
}

}  // namespace storage
