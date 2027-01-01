// Made from packages/web-html/src/handlers.velt by packages/web-html/for_tsc.py: change it there.

import type {
  On,
  UiAnimationEvent,
  UiCompositionEvent,
  UiEvent,
  UiInputEvent,
  UiKeyEvent,
  UiMouseEvent,
  UiPointerEvent,
  UiToggleEvent,
  UiTransitionEvent,
  UiWheelEvent,
} from "./event";

/**
 * `E`: the tag's element, which the event has as its `currentTarget`. The name is `on` and the event's name with capitals where its words begin: `onDblClick` is
 * `dblclick`, `onFocusIn` is `focusin`. Those that only some tags have (`onSubmit`, `onLoad`, `onPlay`, `onClose`) stand with those tags.
 */
export interface Handlers<E> {
  onClick?: On<UiMouseEvent<E>>;
  onDblClick?: On<UiMouseEvent<E>>;
  onAuxClick?: On<UiMouseEvent<E>>;
  onContextMenu?: On<UiMouseEvent<E>>;
  onMouseDown?: On<UiMouseEvent<E>>;
  onMouseUp?: On<UiMouseEvent<E>>;
  onMouseMove?: On<UiMouseEvent<E>>;
  onMouseEnter?: On<UiMouseEvent<E>>;
  onMouseLeave?: On<UiMouseEvent<E>>;
  onMouseOver?: On<UiMouseEvent<E>>;
  onMouseOut?: On<UiMouseEvent<E>>;
  onPointerDown?: On<UiPointerEvent<E>>;
  onPointerUp?: On<UiPointerEvent<E>>;
  onPointerMove?: On<UiPointerEvent<E>>;
  onPointerEnter?: On<UiPointerEvent<E>>;
  onPointerLeave?: On<UiPointerEvent<E>>;
  onPointerOver?: On<UiPointerEvent<E>>;
  onPointerOut?: On<UiPointerEvent<E>>;
  onPointerCancel?: On<UiPointerEvent<E>>;
  onGotPointerCapture?: On<UiPointerEvent<E>>;
  onLostPointerCapture?: On<UiPointerEvent<E>>;
  onWheel?: On<UiWheelEvent<E>>;
  /** What is dragged, and where: a mouse's event. */
  onDragStart?: On<UiMouseEvent<E>>;
  onDrag?: On<UiMouseEvent<E>>;
  onDragEnd?: On<UiMouseEvent<E>>;
  onDragEnter?: On<UiMouseEvent<E>>;
  onDragLeave?: On<UiMouseEvent<E>>;
  onDragOver?: On<UiMouseEvent<E>>;
  onDrop?: On<UiMouseEvent<E>>;
  onTouchStart?: On<UiEvent<E>>;
  onTouchMove?: On<UiEvent<E>>;
  onTouchEnd?: On<UiEvent<E>>;
  onTouchCancel?: On<UiEvent<E>>;
  onKeyDown?: On<UiKeyEvent<E>>;
  onKeyUp?: On<UiKeyEvent<E>>;
  /** Of the element itself; `onFocusIn` and `onFocusOut` also of what is in it. */
  onFocus?: On<UiEvent<E>>;
  onBlur?: On<UiEvent<E>>;
  onFocusIn?: On<UiEvent<E>>;
  onFocusOut?: On<UiEvent<E>>;
  /** Of a field, and of every element that a field is in. */
  onInput?: On<UiInputEvent<E>>;
  onBeforeInput?: On<UiInputEvent<E>>;
  onChange?: On<UiEvent<E>>;
  onCompositionStart?: On<UiCompositionEvent<E>>;
  onCompositionUpdate?: On<UiCompositionEvent<E>>;
  onCompositionEnd?: On<UiCompositionEvent<E>>;
  onCopy?: On<UiEvent<E>>;
  onCut?: On<UiEvent<E>>;
  onPaste?: On<UiEvent<E>>;
  onScroll?: On<UiEvent<E>>;
  onScrollEnd?: On<UiEvent<E>>;
  /** Of a popover, and of `<details>`. */
  onToggle?: On<UiToggleEvent<E>>;
  onBeforeToggle?: On<UiToggleEvent<E>>;
  onTransitionRun?: On<UiTransitionEvent<E>>;
  onTransitionStart?: On<UiTransitionEvent<E>>;
  onTransitionEnd?: On<UiTransitionEvent<E>>;
  onTransitionCancel?: On<UiTransitionEvent<E>>;
  onAnimationStart?: On<UiAnimationEvent<E>>;
  onAnimationIteration?: On<UiAnimationEvent<E>>;
  onAnimationEnd?: On<UiAnimationEvent<E>>;
  onAnimationCancel?: On<UiAnimationEvent<E>>;
}

/** Of what is fetched: an image, a frame, a script, a style sheet. */
export interface Loads<E> {
  onLoad?: On<UiEvent<E>>;
  onError?: On<UiEvent<E>>;
}

/** Of a film or a sound, as it is fetched and played. */
export interface Plays<E> extends Loads<E> {
  onLoadStart?: On<UiEvent<E>>;
  onLoadedMetadata?: On<UiEvent<E>>;
  onLoadedData?: On<UiEvent<E>>;
  onProgress?: On<UiEvent<E>>;
  onCanPlay?: On<UiEvent<E>>;
  onCanPlayThrough?: On<UiEvent<E>>;
  onPlay?: On<UiEvent<E>>;
  onPlaying?: On<UiEvent<E>>;
  onPause?: On<UiEvent<E>>;
  onEnded?: On<UiEvent<E>>;
  onWaiting?: On<UiEvent<E>>;
  onStalled?: On<UiEvent<E>>;
  onSuspend?: On<UiEvent<E>>;
  onAbort?: On<UiEvent<E>>;
  onEmptied?: On<UiEvent<E>>;
  onSeeking?: On<UiEvent<E>>;
  onSeeked?: On<UiEvent<E>>;
  onTimeUpdate?: On<UiEvent<E>>;
  onDurationChange?: On<UiEvent<E>>;
  onRateChange?: On<UiEvent<E>>;
  onVolumeChange?: On<UiEvent<E>>;
}
