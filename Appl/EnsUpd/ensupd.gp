# Ensemble Update
name ensupd.app
longname "Ensemble Update"
tokenchars "ENUP"
tokenid 0
type appl, process, single
class UpdateProcessClass
appobj UpdateApp
heapspace 12000
stack 6000

library geos
library ui
library ansic
library hostif
library minizip

resource AppResource ui-object
resource Interface ui-object
resource Strings lmem read-only shared
resource MonikerResource lmem read-only shared

export UpdateApplicationClass
