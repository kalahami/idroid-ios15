// SPDX-License-Identifier: GPL-2.0-or-later OR LGPL-3.0-or-later

// The prefix of every ObjC++ file of reims-vgpu's guest bundle where it is built for iOS, in
// place of its src/RgfxSdkCompat.h (which declares macOS 27 names for older macOS SDKs).
//
// The bundle is written against the macOS SDK. The iOS SDK declares the same Metal and IOKit
// interfaces and marks the Mac-only members unavailable (managed storage, the 24-bit depth
// formats, the render-target barrier, didModifyRange:, IOConnectAddClient), which makes a use
// of one an error. The bundle's uses stay as they are: they are the paths a Mac application
// takes, and iOS's Metal never hands the device those values. So the two frameworks' headers
// are read here once with the unavailability marks lifted, and nowhere else.
#ifndef IDROID_RGFX_IOS_PREFIX_H_
#define IDROID_RGFX_IOS_PREFIX_H_

#include <Availability.h>
#include <os/availability.h>

#pragma push_macro("API_UNAVAILABLE")
#pragma push_macro("__API_UNAVAILABLE")
#undef API_UNAVAILABLE
#undef __API_UNAVAILABLE
#define API_UNAVAILABLE(...)
#define __API_UNAVAILABLE(...)
#import <Metal/Metal.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/IOReturn.h>
#pragma pop_macro("__API_UNAVAILABLE")
#pragma pop_macro("API_UNAVAILABLE")

// A Mac's GPU location, which the iOS SDK leaves out altogether (MTLDevice.h on macOS).
typedef NS_ENUM(NSUInteger, MTLDeviceLocation) {
	MTLDeviceLocationBuiltIn = 0,
	MTLDeviceLocationSlot = 1,
	MTLDeviceLocationExternal = 2,
	MTLDeviceLocationUnspecified = NSUIntegerMax,
};

// Newest-Metal (Metal 4 / iOS 27) names the bundle's method signatures mention that an older
// iOS SDK can lack (e.g. the iOS 26.5 SDK on a hosted CI runner, and an iOS 15 deployment).
// The bundle only ever refuses these features (it answers "unsupported"), and iOS 15's Metal
// never hands the device these values, so these declarations exist only to let the signatures
// compile — the same role as MTLDeviceLocation above. Skipped on an SDK new enough to have them.
#if __IPHONE_OS_VERSION_MAX_ALLOWED < 270000
typedef NSInteger MTLTensorPlaneType;          // a tensor plane selector (Metal 4)
typedef NSInteger MTLForwardProgressUsage;     // compute pipeline forward-progress usage
@class MTLTensorBufferAttachments;             // used only as a pointer parameter
@interface MTLComputePipelineDescriptor (IDroidIOS15Compat)
@property (nonatomic, readonly) NSInteger forwardProgressUsage;  // read is respondsToSelector-guarded
@end
@interface MTLTextureViewDescriptor (IDroidIOS15Compat)
@property (nonatomic) float minLOD;
@end
#endif

#endif
