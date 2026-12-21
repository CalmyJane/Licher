# Included after OpenWare's Lich/Makefile. Keep upstream sources unchanged.
LICHER := ../../../firmware
$(BUILD)/Owl.o: CPPFLAGS += -include $(LICHER)/Licher.h
$(BUILD)/Owl.o: $(LICHER)/Licher.h $(LICHER)/licher.mk
