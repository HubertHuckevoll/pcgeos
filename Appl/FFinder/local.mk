#include <$(SYSMAKEFILE)>

# Share the existing code segment with the UI-only module.
XCCOMFLAGS += -ntFFProcess_TEXT
