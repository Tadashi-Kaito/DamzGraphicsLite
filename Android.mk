LOCAL_PATH := $(call my-dir)
AML_PSDK_PATH := $(LOCAL_PATH)/deps/aml-psdk

include $(CLEAR_VARS)
LOCAL_MODULE := DamzGraphicsLite64
LOCAL_SRC_FILES := main.cpp $(AML_PSDK_PATH)/mod/logger.cpp $(AML_PSDK_PATH)/mod/config.cpp
LOCAL_C_INCLUDES := $(AML_PSDK_PATH)
LOCAL_CPPFLAGS += -std=c++17 -O2 -fvisibility=hidden
LOCAL_LDLIBS += -llog
include $(BUILD_SHARED_LIBRARY)
