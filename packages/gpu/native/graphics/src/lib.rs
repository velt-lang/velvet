// velvet-gpu (internal): wgpu-native, linked in. Its C functions are asked for by name, so that nothing is loaded from a file.
use std::ffi::{c_char, c_void, CStr};
pub use wgpu_native::*;

extern "C" {
    fn wgpuAdapterAddRef();
    fn wgpuAdapterGetFeatures();
    fn wgpuAdapterGetInfo();
    fn wgpuAdapterGetLimits();
    fn wgpuAdapterHasFeature();
    fn wgpuAdapterInfoFreeMembers();
    fn wgpuAdapterRelease();
    fn wgpuAdapterRequestDevice();
    fn wgpuBindGroupAddRef();
    fn wgpuBindGroupLayoutAddRef();
    fn wgpuBindGroupLayoutRelease();
    fn wgpuBindGroupLayoutSetLabel();
    fn wgpuBindGroupRelease();
    fn wgpuBindGroupSetLabel();
    fn wgpuBufferAddRef();
    fn wgpuBufferDestroy();
    fn wgpuBufferGetConstMappedRange();
    fn wgpuBufferGetMapState();
    fn wgpuBufferGetMappedRange();
    fn wgpuBufferGetSize();
    fn wgpuBufferGetUsage();
    fn wgpuBufferMapAsync();
    fn wgpuBufferReadMappedRange();
    fn wgpuBufferRelease();
    fn wgpuBufferSetLabel();
    fn wgpuBufferUnmap();
    fn wgpuBufferWriteMappedRange();
    fn wgpuCommandBufferAddRef();
    fn wgpuCommandBufferRelease();
    fn wgpuCommandBufferSetLabel();
    fn wgpuCommandEncoderAddRef();
    fn wgpuCommandEncoderBeginComputePass();
    fn wgpuCommandEncoderBeginRenderPass();
    fn wgpuCommandEncoderClearBuffer();
    fn wgpuCommandEncoderClearTexture();
    fn wgpuCommandEncoderCopyBufferToBuffer();
    fn wgpuCommandEncoderCopyBufferToTexture();
    fn wgpuCommandEncoderCopyTextureToBuffer();
    fn wgpuCommandEncoderCopyTextureToTexture();
    fn wgpuCommandEncoderFinish();
    fn wgpuCommandEncoderInsertDebugMarker();
    fn wgpuCommandEncoderPopDebugGroup();
    fn wgpuCommandEncoderPushDebugGroup();
    fn wgpuCommandEncoderRelease();
    fn wgpuCommandEncoderResolveQuerySet();
    fn wgpuCommandEncoderSetLabel();
    fn wgpuCommandEncoderWriteTimestamp();
    fn wgpuComputePassEncoderAddRef();
    fn wgpuComputePassEncoderBeginPipelineStatisticsQuery();
    fn wgpuComputePassEncoderDispatchWorkgroups();
    fn wgpuComputePassEncoderDispatchWorkgroupsIndirect();
    fn wgpuComputePassEncoderEnd();
    fn wgpuComputePassEncoderEndPipelineStatisticsQuery();
    fn wgpuComputePassEncoderInsertDebugMarker();
    fn wgpuComputePassEncoderPopDebugGroup();
    fn wgpuComputePassEncoderPushDebugGroup();
    fn wgpuComputePassEncoderRelease();
    fn wgpuComputePassEncoderSetBindGroup();
    fn wgpuComputePassEncoderSetImmediates();
    fn wgpuComputePassEncoderSetLabel();
    fn wgpuComputePassEncoderSetPipeline();
    fn wgpuComputePassEncoderWriteTimestamp();
    fn wgpuComputePipelineAddRef();
    fn wgpuComputePipelineGetBindGroupLayout();
    fn wgpuComputePipelineRelease();
    fn wgpuComputePipelineSetLabel();
    fn wgpuCreateInstance();
    fn wgpuDeviceAddRef();
    fn wgpuDeviceCreateBindGroup();
    fn wgpuDeviceCreateBindGroupLayout();
    fn wgpuDeviceCreateBuffer();
    fn wgpuDeviceCreateCommandEncoder();
    fn wgpuDeviceCreateComputePipeline();
    fn wgpuDeviceCreateComputePipelineAsync();
    fn wgpuDeviceCreatePipelineLayout();
    fn wgpuDeviceCreateQuerySet();
    fn wgpuDeviceCreateRenderBundleEncoder();
    fn wgpuDeviceCreateRenderPipeline();
    fn wgpuDeviceCreateRenderPipelineAsync();
    fn wgpuDeviceCreateSampler();
    fn wgpuDeviceCreateShaderModule();
    fn wgpuDeviceCreateShaderModuleSpirV();
    fn wgpuDeviceCreateShaderModuleTrusted();
    fn wgpuDeviceCreateTexture();
    fn wgpuDeviceDestroy();
    fn wgpuDeviceGetAdapterInfo();
    fn wgpuDeviceGetFeatures();
    fn wgpuDeviceGetLimits();
    fn wgpuDeviceGetLostFuture();
    fn wgpuDeviceGetNativeMetalDevice();
    fn wgpuDeviceGetQueue();
    fn wgpuDeviceHasFeature();
    fn wgpuDevicePoll();
    fn wgpuDevicePopErrorScope();
    fn wgpuDevicePushErrorScope();
    fn wgpuDeviceRelease();
    fn wgpuDeviceSetLabel();
    fn wgpuDeviceStartGraphicsDebuggerCapture();
    fn wgpuDeviceStopGraphicsDebuggerCapture();
    fn wgpuExternalTextureAddRef();
    fn wgpuExternalTextureRelease();
    fn wgpuExternalTextureSetLabel();
    fn wgpuGenerateReport();
    fn wgpuGetInstanceFeatures();
    fn wgpuGetInstanceLimits();
    fn wgpuGetProcAddress();
    fn wgpuGetVersion();
    fn wgpuHasInstanceFeature();
    fn wgpuInstanceAddRef();
    fn wgpuInstanceCreateSurface();
    fn wgpuInstanceEnumerateAdapters();
    fn wgpuInstanceGetWGSLLanguageFeatures();
    fn wgpuInstanceHasWGSLLanguageFeature();
    fn wgpuInstanceProcessEvents();
    fn wgpuInstanceRelease();
    fn wgpuInstanceRequestAdapter();
    fn wgpuInstanceWaitAny();
    fn wgpuPipelineLayoutAddRef();
    fn wgpuPipelineLayoutRelease();
    fn wgpuPipelineLayoutSetLabel();
    fn wgpuQuerySetAddRef();
    fn wgpuQuerySetDestroy();
    fn wgpuQuerySetGetCount();
    fn wgpuQuerySetGetType();
    fn wgpuQuerySetRelease();
    fn wgpuQuerySetSetLabel();
    fn wgpuQueueAddRef();
    fn wgpuQueueGetNativeMetalCommandQueue();
    fn wgpuQueueGetTimestampPeriod();
    fn wgpuQueueOnSubmittedWorkDone();
    fn wgpuQueueRelease();
    fn wgpuQueueSetLabel();
    fn wgpuQueueSubmit();
    fn wgpuQueueSubmitForIndex();
    fn wgpuQueueWriteBuffer();
    fn wgpuQueueWriteTexture();
    fn wgpuRenderBundleAddRef();
    fn wgpuRenderBundleEncoderAddRef();
    fn wgpuRenderBundleEncoderDraw();
    fn wgpuRenderBundleEncoderDrawIndexed();
    fn wgpuRenderBundleEncoderDrawIndexedIndirect();
    fn wgpuRenderBundleEncoderDrawIndirect();
    fn wgpuRenderBundleEncoderFinish();
    fn wgpuRenderBundleEncoderInsertDebugMarker();
    fn wgpuRenderBundleEncoderPopDebugGroup();
    fn wgpuRenderBundleEncoderPushDebugGroup();
    fn wgpuRenderBundleEncoderRelease();
    fn wgpuRenderBundleEncoderSetBindGroup();
    fn wgpuRenderBundleEncoderSetImmediates();
    fn wgpuRenderBundleEncoderSetIndexBuffer();
    fn wgpuRenderBundleEncoderSetLabel();
    fn wgpuRenderBundleEncoderSetPipeline();
    fn wgpuRenderBundleEncoderSetVertexBuffer();
    fn wgpuRenderBundleRelease();
    fn wgpuRenderBundleSetLabel();
    fn wgpuRenderPassEncoderAddRef();
    fn wgpuRenderPassEncoderBeginOcclusionQuery();
    fn wgpuRenderPassEncoderBeginPipelineStatisticsQuery();
    fn wgpuRenderPassEncoderDraw();
    fn wgpuRenderPassEncoderDrawIndexed();
    fn wgpuRenderPassEncoderDrawIndexedIndirect();
    fn wgpuRenderPassEncoderDrawIndirect();
    fn wgpuRenderPassEncoderEnd();
    fn wgpuRenderPassEncoderEndOcclusionQuery();
    fn wgpuRenderPassEncoderEndPipelineStatisticsQuery();
    fn wgpuRenderPassEncoderExecuteBundles();
    fn wgpuRenderPassEncoderInsertDebugMarker();
    fn wgpuRenderPassEncoderMultiDrawIndexedIndirect();
    fn wgpuRenderPassEncoderMultiDrawIndexedIndirectCount();
    fn wgpuRenderPassEncoderMultiDrawIndirect();
    fn wgpuRenderPassEncoderMultiDrawIndirectCount();
    fn wgpuRenderPassEncoderPopDebugGroup();
    fn wgpuRenderPassEncoderPushDebugGroup();
    fn wgpuRenderPassEncoderRelease();
    fn wgpuRenderPassEncoderSetBindGroup();
    fn wgpuRenderPassEncoderSetBlendConstant();
    fn wgpuRenderPassEncoderSetImmediates();
    fn wgpuRenderPassEncoderSetIndexBuffer();
    fn wgpuRenderPassEncoderSetLabel();
    fn wgpuRenderPassEncoderSetPipeline();
    fn wgpuRenderPassEncoderSetScissorRect();
    fn wgpuRenderPassEncoderSetStencilReference();
    fn wgpuRenderPassEncoderSetVertexBuffer();
    fn wgpuRenderPassEncoderSetViewport();
    fn wgpuRenderPassEncoderWriteTimestamp();
    fn wgpuRenderPipelineAddRef();
    fn wgpuRenderPipelineGetBindGroupLayout();
    fn wgpuRenderPipelineRelease();
    fn wgpuRenderPipelineSetLabel();
    fn wgpuSamplerAddRef();
    fn wgpuSamplerRelease();
    fn wgpuSamplerSetLabel();
    fn wgpuSetLogCallback();
    fn wgpuSetLogLevel();
    fn wgpuShaderModuleAddRef();
    fn wgpuShaderModuleGetCompilationInfo();
    fn wgpuShaderModuleRelease();
    fn wgpuShaderModuleSetLabel();
    fn wgpuSupportedFeaturesFreeMembers();
    fn wgpuSupportedInstanceFeaturesFreeMembers();
    fn wgpuSupportedWGSLLanguageFeaturesFreeMembers();
    fn wgpuSurfaceAddRef();
    fn wgpuSurfaceCapabilitiesFreeMembers();
    fn wgpuSurfaceConfigure();
    fn wgpuSurfaceGetCapabilities();
    fn wgpuSurfaceGetCurrentTexture();
    fn wgpuSurfacePresent();
    fn wgpuSurfaceRelease();
    fn wgpuSurfaceSetLabel();
    fn wgpuSurfaceUnconfigure();
    fn wgpuTextureAddRef();
    fn wgpuTextureCreateView();
    fn wgpuTextureDestroy();
    fn wgpuTextureGetDepthOrArrayLayers();
    fn wgpuTextureGetDimension();
    fn wgpuTextureGetFormat();
    fn wgpuTextureGetHeight();
    fn wgpuTextureGetMipLevelCount();
    fn wgpuTextureGetNativeMetalTexture();
    fn wgpuTextureGetSampleCount();
    fn wgpuTextureGetTextureBindingViewDimension();
    fn wgpuTextureGetUsage();
    fn wgpuTextureGetWidth();
    fn wgpuTextureRelease();
    fn wgpuTextureSetLabel();
    fn wgpuTextureViewAddRef();
    fn wgpuTextureViewRelease();
    fn wgpuTextureViewSetLabel();
}

/// The function of that name; null: wgpu-native has no such function.
unsafe extern "C" fn find(name: *const c_char) -> *const c_void {
    match CStr::from_ptr(name).to_bytes() {
        b"wgpuAdapterAddRef" => wgpuAdapterAddRef as *const c_void,
        b"wgpuAdapterGetFeatures" => wgpuAdapterGetFeatures as *const c_void,
        b"wgpuAdapterGetInfo" => wgpuAdapterGetInfo as *const c_void,
        b"wgpuAdapterGetLimits" => wgpuAdapterGetLimits as *const c_void,
        b"wgpuAdapterHasFeature" => wgpuAdapterHasFeature as *const c_void,
        b"wgpuAdapterInfoFreeMembers" => wgpuAdapterInfoFreeMembers as *const c_void,
        b"wgpuAdapterRelease" => wgpuAdapterRelease as *const c_void,
        b"wgpuAdapterRequestDevice" => wgpuAdapterRequestDevice as *const c_void,
        b"wgpuBindGroupAddRef" => wgpuBindGroupAddRef as *const c_void,
        b"wgpuBindGroupLayoutAddRef" => wgpuBindGroupLayoutAddRef as *const c_void,
        b"wgpuBindGroupLayoutRelease" => wgpuBindGroupLayoutRelease as *const c_void,
        b"wgpuBindGroupLayoutSetLabel" => wgpuBindGroupLayoutSetLabel as *const c_void,
        b"wgpuBindGroupRelease" => wgpuBindGroupRelease as *const c_void,
        b"wgpuBindGroupSetLabel" => wgpuBindGroupSetLabel as *const c_void,
        b"wgpuBufferAddRef" => wgpuBufferAddRef as *const c_void,
        b"wgpuBufferDestroy" => wgpuBufferDestroy as *const c_void,
        b"wgpuBufferGetConstMappedRange" => wgpuBufferGetConstMappedRange as *const c_void,
        b"wgpuBufferGetMapState" => wgpuBufferGetMapState as *const c_void,
        b"wgpuBufferGetMappedRange" => wgpuBufferGetMappedRange as *const c_void,
        b"wgpuBufferGetSize" => wgpuBufferGetSize as *const c_void,
        b"wgpuBufferGetUsage" => wgpuBufferGetUsage as *const c_void,
        b"wgpuBufferMapAsync" => wgpuBufferMapAsync as *const c_void,
        b"wgpuBufferReadMappedRange" => wgpuBufferReadMappedRange as *const c_void,
        b"wgpuBufferRelease" => wgpuBufferRelease as *const c_void,
        b"wgpuBufferSetLabel" => wgpuBufferSetLabel as *const c_void,
        b"wgpuBufferUnmap" => wgpuBufferUnmap as *const c_void,
        b"wgpuBufferWriteMappedRange" => wgpuBufferWriteMappedRange as *const c_void,
        b"wgpuCommandBufferAddRef" => wgpuCommandBufferAddRef as *const c_void,
        b"wgpuCommandBufferRelease" => wgpuCommandBufferRelease as *const c_void,
        b"wgpuCommandBufferSetLabel" => wgpuCommandBufferSetLabel as *const c_void,
        b"wgpuCommandEncoderAddRef" => wgpuCommandEncoderAddRef as *const c_void,
        b"wgpuCommandEncoderBeginComputePass" => wgpuCommandEncoderBeginComputePass as *const c_void,
        b"wgpuCommandEncoderBeginRenderPass" => wgpuCommandEncoderBeginRenderPass as *const c_void,
        b"wgpuCommandEncoderClearBuffer" => wgpuCommandEncoderClearBuffer as *const c_void,
        b"wgpuCommandEncoderClearTexture" => wgpuCommandEncoderClearTexture as *const c_void,
        b"wgpuCommandEncoderCopyBufferToBuffer" => wgpuCommandEncoderCopyBufferToBuffer as *const c_void,
        b"wgpuCommandEncoderCopyBufferToTexture" => wgpuCommandEncoderCopyBufferToTexture as *const c_void,
        b"wgpuCommandEncoderCopyTextureToBuffer" => wgpuCommandEncoderCopyTextureToBuffer as *const c_void,
        b"wgpuCommandEncoderCopyTextureToTexture" => wgpuCommandEncoderCopyTextureToTexture as *const c_void,
        b"wgpuCommandEncoderFinish" => wgpuCommandEncoderFinish as *const c_void,
        b"wgpuCommandEncoderInsertDebugMarker" => wgpuCommandEncoderInsertDebugMarker as *const c_void,
        b"wgpuCommandEncoderPopDebugGroup" => wgpuCommandEncoderPopDebugGroup as *const c_void,
        b"wgpuCommandEncoderPushDebugGroup" => wgpuCommandEncoderPushDebugGroup as *const c_void,
        b"wgpuCommandEncoderRelease" => wgpuCommandEncoderRelease as *const c_void,
        b"wgpuCommandEncoderResolveQuerySet" => wgpuCommandEncoderResolveQuerySet as *const c_void,
        b"wgpuCommandEncoderSetLabel" => wgpuCommandEncoderSetLabel as *const c_void,
        b"wgpuCommandEncoderWriteTimestamp" => wgpuCommandEncoderWriteTimestamp as *const c_void,
        b"wgpuComputePassEncoderAddRef" => wgpuComputePassEncoderAddRef as *const c_void,
        b"wgpuComputePassEncoderBeginPipelineStatisticsQuery" => wgpuComputePassEncoderBeginPipelineStatisticsQuery as *const c_void,
        b"wgpuComputePassEncoderDispatchWorkgroups" => wgpuComputePassEncoderDispatchWorkgroups as *const c_void,
        b"wgpuComputePassEncoderDispatchWorkgroupsIndirect" => wgpuComputePassEncoderDispatchWorkgroupsIndirect as *const c_void,
        b"wgpuComputePassEncoderEnd" => wgpuComputePassEncoderEnd as *const c_void,
        b"wgpuComputePassEncoderEndPipelineStatisticsQuery" => wgpuComputePassEncoderEndPipelineStatisticsQuery as *const c_void,
        b"wgpuComputePassEncoderInsertDebugMarker" => wgpuComputePassEncoderInsertDebugMarker as *const c_void,
        b"wgpuComputePassEncoderPopDebugGroup" => wgpuComputePassEncoderPopDebugGroup as *const c_void,
        b"wgpuComputePassEncoderPushDebugGroup" => wgpuComputePassEncoderPushDebugGroup as *const c_void,
        b"wgpuComputePassEncoderRelease" => wgpuComputePassEncoderRelease as *const c_void,
        b"wgpuComputePassEncoderSetBindGroup" => wgpuComputePassEncoderSetBindGroup as *const c_void,
        b"wgpuComputePassEncoderSetImmediates" => wgpuComputePassEncoderSetImmediates as *const c_void,
        b"wgpuComputePassEncoderSetLabel" => wgpuComputePassEncoderSetLabel as *const c_void,
        b"wgpuComputePassEncoderSetPipeline" => wgpuComputePassEncoderSetPipeline as *const c_void,
        b"wgpuComputePassEncoderWriteTimestamp" => wgpuComputePassEncoderWriteTimestamp as *const c_void,
        b"wgpuComputePipelineAddRef" => wgpuComputePipelineAddRef as *const c_void,
        b"wgpuComputePipelineGetBindGroupLayout" => wgpuComputePipelineGetBindGroupLayout as *const c_void,
        b"wgpuComputePipelineRelease" => wgpuComputePipelineRelease as *const c_void,
        b"wgpuComputePipelineSetLabel" => wgpuComputePipelineSetLabel as *const c_void,
        b"wgpuCreateInstance" => wgpuCreateInstance as *const c_void,
        b"wgpuDeviceAddRef" => wgpuDeviceAddRef as *const c_void,
        b"wgpuDeviceCreateBindGroup" => wgpuDeviceCreateBindGroup as *const c_void,
        b"wgpuDeviceCreateBindGroupLayout" => wgpuDeviceCreateBindGroupLayout as *const c_void,
        b"wgpuDeviceCreateBuffer" => wgpuDeviceCreateBuffer as *const c_void,
        b"wgpuDeviceCreateCommandEncoder" => wgpuDeviceCreateCommandEncoder as *const c_void,
        b"wgpuDeviceCreateComputePipeline" => wgpuDeviceCreateComputePipeline as *const c_void,
        b"wgpuDeviceCreateComputePipelineAsync" => wgpuDeviceCreateComputePipelineAsync as *const c_void,
        b"wgpuDeviceCreatePipelineLayout" => wgpuDeviceCreatePipelineLayout as *const c_void,
        b"wgpuDeviceCreateQuerySet" => wgpuDeviceCreateQuerySet as *const c_void,
        b"wgpuDeviceCreateRenderBundleEncoder" => wgpuDeviceCreateRenderBundleEncoder as *const c_void,
        b"wgpuDeviceCreateRenderPipeline" => wgpuDeviceCreateRenderPipeline as *const c_void,
        b"wgpuDeviceCreateRenderPipelineAsync" => wgpuDeviceCreateRenderPipelineAsync as *const c_void,
        b"wgpuDeviceCreateSampler" => wgpuDeviceCreateSampler as *const c_void,
        b"wgpuDeviceCreateShaderModule" => wgpuDeviceCreateShaderModule as *const c_void,
        b"wgpuDeviceCreateShaderModuleSpirV" => wgpuDeviceCreateShaderModuleSpirV as *const c_void,
        b"wgpuDeviceCreateShaderModuleTrusted" => wgpuDeviceCreateShaderModuleTrusted as *const c_void,
        b"wgpuDeviceCreateTexture" => wgpuDeviceCreateTexture as *const c_void,
        b"wgpuDeviceDestroy" => wgpuDeviceDestroy as *const c_void,
        b"wgpuDeviceGetAdapterInfo" => wgpuDeviceGetAdapterInfo as *const c_void,
        b"wgpuDeviceGetFeatures" => wgpuDeviceGetFeatures as *const c_void,
        b"wgpuDeviceGetLimits" => wgpuDeviceGetLimits as *const c_void,
        b"wgpuDeviceGetLostFuture" => wgpuDeviceGetLostFuture as *const c_void,
        b"wgpuDeviceGetNativeMetalDevice" => wgpuDeviceGetNativeMetalDevice as *const c_void,
        b"wgpuDeviceGetQueue" => wgpuDeviceGetQueue as *const c_void,
        b"wgpuDeviceHasFeature" => wgpuDeviceHasFeature as *const c_void,
        b"wgpuDevicePoll" => wgpuDevicePoll as *const c_void,
        b"wgpuDevicePopErrorScope" => wgpuDevicePopErrorScope as *const c_void,
        b"wgpuDevicePushErrorScope" => wgpuDevicePushErrorScope as *const c_void,
        b"wgpuDeviceRelease" => wgpuDeviceRelease as *const c_void,
        b"wgpuDeviceSetLabel" => wgpuDeviceSetLabel as *const c_void,
        b"wgpuDeviceStartGraphicsDebuggerCapture" => wgpuDeviceStartGraphicsDebuggerCapture as *const c_void,
        b"wgpuDeviceStopGraphicsDebuggerCapture" => wgpuDeviceStopGraphicsDebuggerCapture as *const c_void,
        b"wgpuExternalTextureAddRef" => wgpuExternalTextureAddRef as *const c_void,
        b"wgpuExternalTextureRelease" => wgpuExternalTextureRelease as *const c_void,
        b"wgpuExternalTextureSetLabel" => wgpuExternalTextureSetLabel as *const c_void,
        b"wgpuGenerateReport" => wgpuGenerateReport as *const c_void,
        b"wgpuGetInstanceFeatures" => wgpuGetInstanceFeatures as *const c_void,
        b"wgpuGetInstanceLimits" => wgpuGetInstanceLimits as *const c_void,
        b"wgpuGetProcAddress" => wgpuGetProcAddress as *const c_void,
        b"wgpuGetVersion" => wgpuGetVersion as *const c_void,
        b"wgpuHasInstanceFeature" => wgpuHasInstanceFeature as *const c_void,
        b"wgpuInstanceAddRef" => wgpuInstanceAddRef as *const c_void,
        b"wgpuInstanceCreateSurface" => wgpuInstanceCreateSurface as *const c_void,
        b"wgpuInstanceEnumerateAdapters" => wgpuInstanceEnumerateAdapters as *const c_void,
        b"wgpuInstanceGetWGSLLanguageFeatures" => wgpuInstanceGetWGSLLanguageFeatures as *const c_void,
        b"wgpuInstanceHasWGSLLanguageFeature" => wgpuInstanceHasWGSLLanguageFeature as *const c_void,
        b"wgpuInstanceProcessEvents" => wgpuInstanceProcessEvents as *const c_void,
        b"wgpuInstanceRelease" => wgpuInstanceRelease as *const c_void,
        b"wgpuInstanceRequestAdapter" => wgpuInstanceRequestAdapter as *const c_void,
        b"wgpuInstanceWaitAny" => wgpuInstanceWaitAny as *const c_void,
        b"wgpuPipelineLayoutAddRef" => wgpuPipelineLayoutAddRef as *const c_void,
        b"wgpuPipelineLayoutRelease" => wgpuPipelineLayoutRelease as *const c_void,
        b"wgpuPipelineLayoutSetLabel" => wgpuPipelineLayoutSetLabel as *const c_void,
        b"wgpuQuerySetAddRef" => wgpuQuerySetAddRef as *const c_void,
        b"wgpuQuerySetDestroy" => wgpuQuerySetDestroy as *const c_void,
        b"wgpuQuerySetGetCount" => wgpuQuerySetGetCount as *const c_void,
        b"wgpuQuerySetGetType" => wgpuQuerySetGetType as *const c_void,
        b"wgpuQuerySetRelease" => wgpuQuerySetRelease as *const c_void,
        b"wgpuQuerySetSetLabel" => wgpuQuerySetSetLabel as *const c_void,
        b"wgpuQueueAddRef" => wgpuQueueAddRef as *const c_void,
        b"wgpuQueueGetNativeMetalCommandQueue" => wgpuQueueGetNativeMetalCommandQueue as *const c_void,
        b"wgpuQueueGetTimestampPeriod" => wgpuQueueGetTimestampPeriod as *const c_void,
        b"wgpuQueueOnSubmittedWorkDone" => wgpuQueueOnSubmittedWorkDone as *const c_void,
        b"wgpuQueueRelease" => wgpuQueueRelease as *const c_void,
        b"wgpuQueueSetLabel" => wgpuQueueSetLabel as *const c_void,
        b"wgpuQueueSubmit" => wgpuQueueSubmit as *const c_void,
        b"wgpuQueueSubmitForIndex" => wgpuQueueSubmitForIndex as *const c_void,
        b"wgpuQueueWriteBuffer" => wgpuQueueWriteBuffer as *const c_void,
        b"wgpuQueueWriteTexture" => wgpuQueueWriteTexture as *const c_void,
        b"wgpuRenderBundleAddRef" => wgpuRenderBundleAddRef as *const c_void,
        b"wgpuRenderBundleEncoderAddRef" => wgpuRenderBundleEncoderAddRef as *const c_void,
        b"wgpuRenderBundleEncoderDraw" => wgpuRenderBundleEncoderDraw as *const c_void,
        b"wgpuRenderBundleEncoderDrawIndexed" => wgpuRenderBundleEncoderDrawIndexed as *const c_void,
        b"wgpuRenderBundleEncoderDrawIndexedIndirect" => wgpuRenderBundleEncoderDrawIndexedIndirect as *const c_void,
        b"wgpuRenderBundleEncoderDrawIndirect" => wgpuRenderBundleEncoderDrawIndirect as *const c_void,
        b"wgpuRenderBundleEncoderFinish" => wgpuRenderBundleEncoderFinish as *const c_void,
        b"wgpuRenderBundleEncoderInsertDebugMarker" => wgpuRenderBundleEncoderInsertDebugMarker as *const c_void,
        b"wgpuRenderBundleEncoderPopDebugGroup" => wgpuRenderBundleEncoderPopDebugGroup as *const c_void,
        b"wgpuRenderBundleEncoderPushDebugGroup" => wgpuRenderBundleEncoderPushDebugGroup as *const c_void,
        b"wgpuRenderBundleEncoderRelease" => wgpuRenderBundleEncoderRelease as *const c_void,
        b"wgpuRenderBundleEncoderSetBindGroup" => wgpuRenderBundleEncoderSetBindGroup as *const c_void,
        b"wgpuRenderBundleEncoderSetImmediates" => wgpuRenderBundleEncoderSetImmediates as *const c_void,
        b"wgpuRenderBundleEncoderSetIndexBuffer" => wgpuRenderBundleEncoderSetIndexBuffer as *const c_void,
        b"wgpuRenderBundleEncoderSetLabel" => wgpuRenderBundleEncoderSetLabel as *const c_void,
        b"wgpuRenderBundleEncoderSetPipeline" => wgpuRenderBundleEncoderSetPipeline as *const c_void,
        b"wgpuRenderBundleEncoderSetVertexBuffer" => wgpuRenderBundleEncoderSetVertexBuffer as *const c_void,
        b"wgpuRenderBundleRelease" => wgpuRenderBundleRelease as *const c_void,
        b"wgpuRenderBundleSetLabel" => wgpuRenderBundleSetLabel as *const c_void,
        b"wgpuRenderPassEncoderAddRef" => wgpuRenderPassEncoderAddRef as *const c_void,
        b"wgpuRenderPassEncoderBeginOcclusionQuery" => wgpuRenderPassEncoderBeginOcclusionQuery as *const c_void,
        b"wgpuRenderPassEncoderBeginPipelineStatisticsQuery" => wgpuRenderPassEncoderBeginPipelineStatisticsQuery as *const c_void,
        b"wgpuRenderPassEncoderDraw" => wgpuRenderPassEncoderDraw as *const c_void,
        b"wgpuRenderPassEncoderDrawIndexed" => wgpuRenderPassEncoderDrawIndexed as *const c_void,
        b"wgpuRenderPassEncoderDrawIndexedIndirect" => wgpuRenderPassEncoderDrawIndexedIndirect as *const c_void,
        b"wgpuRenderPassEncoderDrawIndirect" => wgpuRenderPassEncoderDrawIndirect as *const c_void,
        b"wgpuRenderPassEncoderEnd" => wgpuRenderPassEncoderEnd as *const c_void,
        b"wgpuRenderPassEncoderEndOcclusionQuery" => wgpuRenderPassEncoderEndOcclusionQuery as *const c_void,
        b"wgpuRenderPassEncoderEndPipelineStatisticsQuery" => wgpuRenderPassEncoderEndPipelineStatisticsQuery as *const c_void,
        b"wgpuRenderPassEncoderExecuteBundles" => wgpuRenderPassEncoderExecuteBundles as *const c_void,
        b"wgpuRenderPassEncoderInsertDebugMarker" => wgpuRenderPassEncoderInsertDebugMarker as *const c_void,
        b"wgpuRenderPassEncoderMultiDrawIndexedIndirect" => wgpuRenderPassEncoderMultiDrawIndexedIndirect as *const c_void,
        b"wgpuRenderPassEncoderMultiDrawIndexedIndirectCount" => wgpuRenderPassEncoderMultiDrawIndexedIndirectCount as *const c_void,
        b"wgpuRenderPassEncoderMultiDrawIndirect" => wgpuRenderPassEncoderMultiDrawIndirect as *const c_void,
        b"wgpuRenderPassEncoderMultiDrawIndirectCount" => wgpuRenderPassEncoderMultiDrawIndirectCount as *const c_void,
        b"wgpuRenderPassEncoderPopDebugGroup" => wgpuRenderPassEncoderPopDebugGroup as *const c_void,
        b"wgpuRenderPassEncoderPushDebugGroup" => wgpuRenderPassEncoderPushDebugGroup as *const c_void,
        b"wgpuRenderPassEncoderRelease" => wgpuRenderPassEncoderRelease as *const c_void,
        b"wgpuRenderPassEncoderSetBindGroup" => wgpuRenderPassEncoderSetBindGroup as *const c_void,
        b"wgpuRenderPassEncoderSetBlendConstant" => wgpuRenderPassEncoderSetBlendConstant as *const c_void,
        b"wgpuRenderPassEncoderSetImmediates" => wgpuRenderPassEncoderSetImmediates as *const c_void,
        b"wgpuRenderPassEncoderSetIndexBuffer" => wgpuRenderPassEncoderSetIndexBuffer as *const c_void,
        b"wgpuRenderPassEncoderSetLabel" => wgpuRenderPassEncoderSetLabel as *const c_void,
        b"wgpuRenderPassEncoderSetPipeline" => wgpuRenderPassEncoderSetPipeline as *const c_void,
        b"wgpuRenderPassEncoderSetScissorRect" => wgpuRenderPassEncoderSetScissorRect as *const c_void,
        b"wgpuRenderPassEncoderSetStencilReference" => wgpuRenderPassEncoderSetStencilReference as *const c_void,
        b"wgpuRenderPassEncoderSetVertexBuffer" => wgpuRenderPassEncoderSetVertexBuffer as *const c_void,
        b"wgpuRenderPassEncoderSetViewport" => wgpuRenderPassEncoderSetViewport as *const c_void,
        b"wgpuRenderPassEncoderWriteTimestamp" => wgpuRenderPassEncoderWriteTimestamp as *const c_void,
        b"wgpuRenderPipelineAddRef" => wgpuRenderPipelineAddRef as *const c_void,
        b"wgpuRenderPipelineGetBindGroupLayout" => wgpuRenderPipelineGetBindGroupLayout as *const c_void,
        b"wgpuRenderPipelineRelease" => wgpuRenderPipelineRelease as *const c_void,
        b"wgpuRenderPipelineSetLabel" => wgpuRenderPipelineSetLabel as *const c_void,
        b"wgpuSamplerAddRef" => wgpuSamplerAddRef as *const c_void,
        b"wgpuSamplerRelease" => wgpuSamplerRelease as *const c_void,
        b"wgpuSamplerSetLabel" => wgpuSamplerSetLabel as *const c_void,
        b"wgpuSetLogCallback" => wgpuSetLogCallback as *const c_void,
        b"wgpuSetLogLevel" => wgpuSetLogLevel as *const c_void,
        b"wgpuShaderModuleAddRef" => wgpuShaderModuleAddRef as *const c_void,
        b"wgpuShaderModuleGetCompilationInfo" => wgpuShaderModuleGetCompilationInfo as *const c_void,
        b"wgpuShaderModuleRelease" => wgpuShaderModuleRelease as *const c_void,
        b"wgpuShaderModuleSetLabel" => wgpuShaderModuleSetLabel as *const c_void,
        b"wgpuSupportedFeaturesFreeMembers" => wgpuSupportedFeaturesFreeMembers as *const c_void,
        b"wgpuSupportedInstanceFeaturesFreeMembers" => wgpuSupportedInstanceFeaturesFreeMembers as *const c_void,
        b"wgpuSupportedWGSLLanguageFeaturesFreeMembers" => wgpuSupportedWGSLLanguageFeaturesFreeMembers as *const c_void,
        b"wgpuSurfaceAddRef" => wgpuSurfaceAddRef as *const c_void,
        b"wgpuSurfaceCapabilitiesFreeMembers" => wgpuSurfaceCapabilitiesFreeMembers as *const c_void,
        b"wgpuSurfaceConfigure" => wgpuSurfaceConfigure as *const c_void,
        b"wgpuSurfaceGetCapabilities" => wgpuSurfaceGetCapabilities as *const c_void,
        b"wgpuSurfaceGetCurrentTexture" => wgpuSurfaceGetCurrentTexture as *const c_void,
        b"wgpuSurfacePresent" => wgpuSurfacePresent as *const c_void,
        b"wgpuSurfaceRelease" => wgpuSurfaceRelease as *const c_void,
        b"wgpuSurfaceSetLabel" => wgpuSurfaceSetLabel as *const c_void,
        b"wgpuSurfaceUnconfigure" => wgpuSurfaceUnconfigure as *const c_void,
        b"wgpuTextureAddRef" => wgpuTextureAddRef as *const c_void,
        b"wgpuTextureCreateView" => wgpuTextureCreateView as *const c_void,
        b"wgpuTextureDestroy" => wgpuTextureDestroy as *const c_void,
        b"wgpuTextureGetDepthOrArrayLayers" => wgpuTextureGetDepthOrArrayLayers as *const c_void,
        b"wgpuTextureGetDimension" => wgpuTextureGetDimension as *const c_void,
        b"wgpuTextureGetFormat" => wgpuTextureGetFormat as *const c_void,
        b"wgpuTextureGetHeight" => wgpuTextureGetHeight as *const c_void,
        b"wgpuTextureGetMipLevelCount" => wgpuTextureGetMipLevelCount as *const c_void,
        b"wgpuTextureGetNativeMetalTexture" => wgpuTextureGetNativeMetalTexture as *const c_void,
        b"wgpuTextureGetSampleCount" => wgpuTextureGetSampleCount as *const c_void,
        b"wgpuTextureGetTextureBindingViewDimension" => wgpuTextureGetTextureBindingViewDimension as *const c_void,
        b"wgpuTextureGetUsage" => wgpuTextureGetUsage as *const c_void,
        b"wgpuTextureGetWidth" => wgpuTextureGetWidth as *const c_void,
        b"wgpuTextureRelease" => wgpuTextureRelease as *const c_void,
        b"wgpuTextureSetLabel" => wgpuTextureSetLabel as *const c_void,
        b"wgpuTextureViewAddRef" => wgpuTextureViewAddRef as *const c_void,
        b"wgpuTextureViewRelease" => wgpuTextureViewRelease as *const c_void,
        b"wgpuTextureViewSetLabel" => wgpuTextureViewSetLabel as *const c_void,
        _ => std::ptr::null(),
    }
}

/// `find`, for C that is linked apart from this.
#[no_mangle]
pub extern "C" fn velvet_wgpu_finder() -> *const c_void {
    find as *const c_void
}
