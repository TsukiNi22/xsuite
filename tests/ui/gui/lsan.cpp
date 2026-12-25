/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author TsukiNi

File Name:
##  @file lsan.cpp

File Description:
##  What the fonts keep until the end of the process: not reported by LeakSanitizer (only them, not all of Qt)
\**************************************************************/

//----------------------------------------------------------------//
/* FUNCTION */

// Read by LeakSanitizer before its report (Asan builds), never called otherwise
extern "C" const char* __lsan_default_suppressions(void) {
    return "leak:QFontDatabasePrivate\nleak:QFontCache\nleak:QFreetypeFace\nleak:libfontconfig\nleak:libfreetype\n";
}
