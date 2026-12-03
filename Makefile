DIRS = shared utils core config launcher fpsconfig loader

ifneq ($(OS),Windows_NT)
DIRS+= po
endif

BUILDDIRS = $(DIRS:%=build-%)
INSTALLDIRS = $(DIRS:%=install-%)
CLEANDIRS = $(DIRS:%=clean-%)
UNINSTALLDIRS = $(DIRS:%=uninstall-%)

all: $(BUILDDIRS)
$(DIRS): $(BUILDDIRS)
$(BUILDDIRS):
	$(MAKE) -C $(@:build-%=%)

build-utils: build-shared
build-core: build-shared
build-config: build-shared
build-launcher: build-shared
build-fpsconfig: build-shared
build-loader: build-shared

clean: $(CLEANDIRS) clean-haptic-tests

clean-haptic-tests:
	$(MAKE) -C core/test/haptic clean
$(CLEANDIRS): 
	$(MAKE) -C $(@:clean-%=%) clean

ifeq ($(OS),Windows_NT)
DLLS =$(shell ntldd -R {core,config,fpsconfig,launcher,loader}/*.exe | grep -F 'C:\msys64\ucrt64\bin\' | sed "s/.*=> //g" | cut -d' ' -f 1 | sed 's/\\/\\\\/g' | xargs cygpath -u | sort | uniq)\
        $(shell ntldd -R shared/*/*.dll | grep -F 'C:\msys64\ucrt64\bin\' | sed "s/.*=> //g" | cut -d' ' -f 1 | sed 's/\\/\\\\/g' | xargs cygpath -u | sort | uniq)\
        $(shell for target in ../Dependencies/wxWidgets-3.3.4/bin/wxbase334u_gcc_custom.dll ../Dependencies/wxWidgets-3.3.4/bin/wxmsw334u_core_gcc_custom.dll /ucrt64/bin/libserialport-0.dll /ucrt64/bin/libhidapi-0.dll /ucrt64/bin/libreadline8.dll /ucrt64/bin/libftdi1.dll /ucrt64/bin/libtermcap-0.dll /ucrt64/bin/libusb-0-1-4.dll /ucrt64/bin/avrdude.exe; do ntldd -R "$$target"; done | grep -F 'C:\msys64\ucrt64\bin\' | sed "s/.*=> //g" | cut -d' ' -f 1 | sed 's/\\/\\\\/g' | xargs cygpath -u | sort | uniq)
install: all
	mkdir -p setup
	for DLL in $(DLLS); \
    do \
	  cp -f $$DLL setup; \
    done
	# Dépendances wxWidgets 3.3.4 du Launcher
	cp -f ../Dependencies/wxWidgets-3.3.4/bin/wxbase334u_gcc_custom.dll setup
	cp -f ../Dependencies/wxWidgets-3.3.4/bin/wxmsw334u_core_gcc_custom.dll setup
	cp -f /ucrt64/bin/libserialport-0.dll setup
	cp -f /ucrt64/bin/libhidapi-0.dll setup
	cp -f /ucrt64/bin/libreadline8.dll setup
	cp -f /ucrt64/bin/libftdi1.dll setup
	cp -f /ucrt64/bin/libtermcap-0.dll setup
	cp -f /ucrt64/bin/libusb-0-1-4.dll setup
	cp -u -f core/gimx setup/gimx.exe
	cp -u -f config/gimx-config setup/gimx-config.exe
	cp -u -f launcher/gimx-launcher setup/gimx-launcher.exe
	cp -u -f fpsconfig/gimx-fpsconfig setup/gimx-fpsconfig.exe
	cp -u -f loader/gimx-loader setup/gimx-loader.exe
	cp -u -f shared/gimxinput/src/windows/gamecontrollerdb.txt setup
	mkdir -p setup/share/locale
	for translation in po/*.po; \
  do \
    po=$$(basename "$${translation}" .po); \
    mkdir -p setup/share/locale/$$po/LC_MESSAGES; \
    msgfmt -o setup/share/locale/$$po/LC_MESSAGES/gimx.mo po/$$po.po; \
  done
	mkdir -p setup/ssl/certs
	cp -u -f /etc/pki/ca-trust/extracted/pem/tls-ca-bundle.pem setup/ssl/certs/ca-bundle.crt
	cp -u -f shared/*/*.dll setup
	mkdir -p setup/firmware
	for fw in loader/firmware/*.hex; \
  do \
    cp -u -f $$fw setup/firmware; \
  done
ifeq ($(MSYSTEM),UCRT64)
	cp -f /ucrt64/bin/avrdude.exe setup
	cp -f /ucrt64/etc/avrdude.conf setup
else ifeq ($(MSYSTEM),MINGW64)
	cp -f /mingw64/bin/avrdude.exe setup
	cp -f /mingw64/bin/avrdude.conf setup
else
	cp -f /mingw32/bin/avrdude.exe setup
	cp -f /mingw32/bin/avrdude.conf setup
endif

.PHONY: clean-haptic-tests
.PHONY: subdirs $(DIRS)
.PHONY: subdirs $(BUILDDIRS)
.PHONY: subdirs $(CLEANDIRS)
.PHONY: all install clean
else

install: $(INSTALLDIRS) all
$(INSTALLDIRS):
	$(MAKE) -C $(@:install-%=%) install

uninstall: $(UNINSTALLDIRS)
$(UNINSTALLDIRS):
	$(MAKE) -C $(@:uninstall-%=%) uninstall

really-clean: clean uninstall

.PHONY: clean-haptic-tests
.PHONY: subdirs $(DIRS)
.PHONY: subdirs $(BUILDDIRS)
.PHONY: subdirs $(INSTALLDIRS)
.PHONY: subdirs $(UNINSTALLDIRS)
.PHONY: subdirs $(CLEANDIRS)
.PHONY: all install uninstall clean
endif
