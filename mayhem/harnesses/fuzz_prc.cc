// Parses the input as a PRC config page (load_prc_file_data -> ConfigPage::read_prc) and reads
// every declaration's value back as string / int / double / bool words, then unloads the page
// so the process-global config is restored before the next input.
#include "fuzz_common.h"
#include "configPage.h"
#include "configDeclaration.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  std::string text((const char *)data, size);
  ConfigPage *page = load_prc_file_data("fuzz-input", text);
  if (page == nullptr) {
    return 0;
  }
  size_t n = page->get_num_declarations();
  for (size_t i = 0; i < n; ++i) {
    const ConfigDeclaration *decl = page->get_declaration(i);
    decl->get_string_value();
    size_t words = decl->get_num_words();
    for (size_t w = 0; w < words && w < 16; ++w) {
      decl->get_string_word(w);
      decl->get_bool_word(w);
      decl->get_int_word(w);
      decl->get_int64_word(w);
      decl->get_double_word(w);
    }
  }
  unload_prc_file(page);
  return 0;
}
