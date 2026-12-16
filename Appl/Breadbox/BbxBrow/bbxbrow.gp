# Linker definition for WebMagick, the PC/GEOS Ensemble web browser.
# Names the application/process classes, imported libraries and exported
# object classes, and assigns UI/data/code resource attributes. In particular,
# URLFetchEngine_TEXT is fixed because worker thread entry code lives there.
# local.mk passes build-option defines used by the conditional declarations.
#
##############################################################################
#
# PROJECT:      BbxBrow
# FILE:         bbxbrow.gp
#
# AUTHOR:       Marcus Gröber and Lysle Shields
#
##############################################################################

name bbxbrow.app
longname   "WebMagick"

type       appl, process, single
class      HTMLVProcessClass
export     HTMLVApplicationClass
appobj     HTMLVApp

tokenchars "WMK3"
tokenid    16431

heapspace  64k

stack      8000

library    geos
library    ui
library    ansic
library    text
library    spool
library    html4par
library    ibms
library    netutils
library    cookies

# Uncomment the following when building a version with strong heap checking:
#library    hwlib

#library hlfind

#library     bboxlog

# Only needed for COMPILE_OPTION_PARENTAL_CONTROL
library	   parentc

# Only needed for COMPILE_OPTION_IDIAL_CONTROL
library	   idialc

# Embedded WAV playback
library	   wav

ifdef EMAIL_ACCT_CMD
library    mailhub
endif

# For OpenConnection
library    socket

# Keep the existing resource IDs. Append new resources after this list.
nosort

resource         URLFetchEngine_TEXT                code fixed
resource         ASM_TEXT                           code read-only shared discardable
resource         UIAction_TEXT                      code read-only shared discardable
resource         Navigation_TEXT                    code read-only shared discardable
resource         HTMLVIEW_TEXT                      code read-only shared discardable
resource         UIRare_TEXT                        code read-only shared discardable
resource         UIOften_TEXT                       code read-only shared discardable
resource         LoadURL_TEXT                       code read-only shared discardable
resource         scrapbk_TEXT                       code read-only shared discardable
resource         AWATCHER_TEXT                      code read-only shared discardable
resource         GLBANIM_TEXT                       code read-only shared discardable
resource         OpenClos_TEXT                      code read-only shared discardable
resource         StatText_TEXT                      code read-only shared discardable
resource         Init_TEXT                          code read-only shared discardable
resource         URLDocument_TEXT                   code read-only shared discardable
resource         URLDocumentControl_TEXT            code read-only shared discardable
resource         URLFrame_TEXT                      code read-only shared discardable
resource         FRFETCH3_TEXT                      code read-only shared discardable
resource         FRFETCH_TEXT                       code read-only shared discardable
resource         FRFETCH2_TEXT                      code read-only shared discardable
resource         URLText_TEXT                       code read-only shared discardable
resource         URLTEXT2_TEXT                      code read-only shared discardable
resource         NAVCACHE_TEXT                      code read-only shared discardable
resource         ImportG_TEXT                       code read-only shared discardable
resource ifdef   FAVORCLS_TEXT                      code read-only shared discardable
resource ifdef   FAVORITE_TEXT                      code read-only shared discardable
resource         DownloadProgressDialogResource     ui-object
resource         AppResource                        ui-object
resource         FileResource                       ui-object
resource         EditResource                       ui-object
resource         ViewResource                       ui-object
resource         OptionsResource                    ui-object
resource         NavigateResource                   ui-object
resource ifdef   FavoriteManagerResource            object
resource ifdef   FavoriteUIResource                 ui-object
resource ifdef   FavoriteUIOrganizeResource         ui-object
resource ifdef   FavoriteUIListDialogResource       ui-object
resource ifdef   FavoriteCreateResource             ui-object
resource ifdef   FavoriteCreateGroupResource        ui-object
resource         HTMLMenuResource                   ui-object
resource         SearchResource                     ui-object
resource         WindowResource                     ui-object
resource         DownloadDialogResource             ui-object
resource         CacheCleanupDialogResource         ui-object
resource         StatusResource                     ui-object
resource         ToolbarResource                    ui-object
resource         HelpUIResource                     ui-object
resource         HelpFrameResource                  object
resource         PCRootResource                     object
resource         PCResource                         ui-object
resource         ToolMonikerResource                ui-object
resource         TopIcons1Resource                  ui-object
resource         TopIcons2Resource                  ui-object
resource         TopIcons3Resource                  ui-object
resource         TopIcons4Resource                  lmem read-only shared
resource         Interface                          ui-object
resource         HTMLResource                       lmem read-only shared
resource         GlobeResource1                     lmem
resource         GlobeResource2                     lmem
resource         GlobeResource3                     lmem
resource         GlobeResource4                     lmem
resource         GlobeResource5                     lmem
resource         GlobeResource6                     lmem
resource         GlobeResource7                     lmem
resource         GlobeResource8                     lmem
resource         GlobeResource9                     lmem
resource         GlobeResource10                    lmem
resource         GlobeResource11                    lmem
resource         GlobeResource12                    lmem
resource         GlobeResource13                    lmem
resource         GlobeResource14                    lmem
resource         GlobeResource15                    lmem
resource         DocGroupResource                   object
resource         UIResource                         ui-object
resource         ViewGroupTemplateResource          ui-object
resource         ViewTemplateResource               ui-object
resource         FrameResource                      object
resource         FrameTemplateResource              object
resource         TextResource                       object
resource         URLFetchEngineResource             object
resource         ImportThreadEngineResource         object
resource ifdef   FavoritesStrings                   lmem read-only shared



ifdef COMPILE_OPTION_BOOKMARKS
resource   BookmarkUIResource   ui-object
export     BookmarksDialogClass
endif

ifdef COMPILE_OPTION_FAVORITES
export     FavoritesDialogClass
export     FavoriteCreateDialogClass
export     FavoriteCreateGroupDialogClass
endif

ifdef COMPILE_OPTION_LOCAL_PAGES
resource   LocalUIResource      ui-object
endif

export     URLDocumentControlClass
export     URLDocumentClass
export     URLFrameClass
export     URLTextClass
export     URLFetchEngineClass
export     ImportThreadEngineClass
export     StatusTextClass
export     URLEntryClass

#if NOT COMPILE_OPTION_TURN_OFF_LOGO... ifndef doesn't work
export     GlobeAnimClass

export     WMViewControlClass
export     WMSearchReplaceControlClass

ifdef COMPILE_OPTION_FAVORITES
export     FavoriteManagerClass
endif

export     URLDocumentGroupClass
export	   FastStatusClass

ifdef JAVASCRIPT_SUPPORT
resource   ContinueSegment              code fixed
resource   JSUIResource                 ui-object
endif

ifdef COMPILE_OPTION_PROFILING_ON
#library profpnt
endif

ifdef JAVASCRIPT_SUPPORT
resource   WindowOpenUIResource       ui-object
resource   WindowOpenFrameResource    object
export     WindowOpenInteractionClass
endif

usernotes "Copyright 1994-2002  Breadbox Computer Company LLC  All Rights Reserved"

# Progressive image callbacks and stream helpers use one small resource.
resource URLTextProgress_TEXT code read-only shared discardable
