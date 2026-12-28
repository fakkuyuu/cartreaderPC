#ifdef PC136_UI_PAGES
  unsigned count = 0;
  for (unsigned page = 0; page < 32; ++page) {
    for (unsigned slot = 0; slot < 16; ++slot) {
      const char* label = PackedUi::keys[page][slot];
      if (!label) continue;
      ++count;
      unsigned id = 16 * page + slot;
      assert(PackedUi::lookup(label) == id);
      if (id < 256) outputs(PackedUi::First(id), label);
      else outputs(PackedUi::Second(id - 256), label);
    }
  }
#ifdef HW3
  assert(count == 497);
#else
  assert(count == 483);
#endif
#endif
  checkOutputs();
