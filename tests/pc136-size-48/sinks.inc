// Invoke each indexed overload. The fallback path is also exercised by
// checkOutputs() from R31. Validate the order of the three output streams.
template<class T> static void outputs(T label, const char* s) {
  std::string d, p, l;
  for (; *s; ++s) {
    d += 'd'; d += *s;
    p += 'p'; p += *s;
    l += 'l'; l += *s;
  }
  const std::string plain = d + p + "?" + l;
  const std::string line = d + ">" + p + "p\n?" + l + "l\n";
  print_Msg(label); expect(plain);
  println_Msg(label); expect(line);
  print_Error(label); expect(line + "E");
  try { print_FatalError(label); } catch (int e) { assert(e == 1); }
  expect(line + "EF");
  printAndRefresh(label); expect(plain + "U");
  printLineAndRefresh(label); expect(line + "U");
  clearAndPrintFlashLine(label); expect("C" + line);
  pcPrintFlash(label); expect(p);
  pcPrintlnFlash(label); expect(p + "p\n");
  display.left = 0;
  println_Msg(label); expect("!>" + p + "p\n?" + l + "l\n");
  display.left = -1;
}
