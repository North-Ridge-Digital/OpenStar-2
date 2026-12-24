/* TwcQueueArray.c
 * ============================================================================
 * Circular pointer queue (vendored GstQueueArray).
 *
 * Purpose in the pipeline: the ring buffer behind TwcQueue.c (the "twcqueue"
 * element used as the fill-gaps / frame-queue stage of TwcEsDecodeBin and
 * other TWC elements).  Fixed initial capacity, 1.5x growth on overflow
 * (with linearized re-wrap when the ring has wrapped), O(1) pop/push,
 * mid-ring element drop and linear search.
 *
 * Key data structures: GstQueueArray (see include/TwcQueueArray.h).
 *
 * Traceability: binary I2JPipeline.exe, CU ../I2jGstLib/TwcQueueArray.c,
 * 9 functions at 0x00459f8c..0x0045a413.  The g_assert()s below are real:
 * they carry their original file/line strings from the binary
 * ("../I2jGstLib/TwcQueueArray.c", lines 131..188).
 * ============================================================================
 */

#include <string.h>   /* memcpy/memmove */
#include <glib.h>
#include "TwcQueueArray.h"

/* ring element pointer size used by the original (32-bit build: 4) */
#define ELEM_SIZE ((int)sizeof(gpointer))

/* ---------------------------------------------------------------------------
 * FUNCTION : gst_queue_array_init
 * ADDRESS  : 0x00459f8c .. 0x00459fc7   (IDA ea 0x459f8c)
 * SOURCE   : TwcQueueArray.c:27
 * SUMMARY  : Initialize a caller-allocated ring with `initial_size` slots.
 * ------------------------------------------------------------------------- */
void gst_queue_array_init(GstQueueArray *array, guint initial_size)
{
  array->size = initial_size;
  array->array = (gpointer *)g_malloc0_n(initial_size, ELEM_SIZE);
  array->head = 0;
  array->tail = 0;
  array->length = 0;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : gst_queue_array_new
 * ADDRESS  : 0x00459fc8 .. 0x0045a011   (IDA ea 0x459fc8)
 * SOURCE   : TwcQueueArray.c:38
 * SUMMARY  : Allocate and initialize a ring (g_malloc(20) == sizeof struct).
 * ------------------------------------------------------------------------- */
GstQueueArray *gst_queue_array_new(guint initial_size)
{
  GstQueueArray *array = (GstQueueArray *)g_malloc(sizeof(GstQueueArray));
  array->size = initial_size;
  array->array = (gpointer *)g_malloc0_n(initial_size, ELEM_SIZE);
  array->head = 0;
  array->tail = 0;
  array->length = 0;
  return array;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : gst_queue_array_pop_head
 * ADDRESS  : 0x0045a014 .. 0x0045a042   (IDA ea 0x45a014)
 * SOURCE   : TwcQueueArray.c:48
 * SUMMARY  : Pop the oldest element; NULL when empty.
 * ------------------------------------------------------------------------- */
gpointer gst_queue_array_pop_head(GstQueueArray *array)
{
  guint length = array->length;
  guint head;
  gpointer data;

  if ( length == 0 )
    return NULL;
  head = array->head;
  data = array->array[head];
  array->head = (head + 1) % array->size;
  array->length = length - 1;
  return data;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : gst_queue_array_push_tail
 * ADDRESS  : 0x0045a044 .. 0x0045a0fc   (IDA ea 0x45a044)
 * SOURCE   : TwcQueueArray.c:63
 * SUMMARY  : Append an element.  When full, grow capacity to 3/2x; if the
 *            ring has wrapped (tail != 0) the elements are linearized into
 *            the fresh buffer (tail run copied after the head run), else the
 *            buffer is simply reallocated in place.
 * ------------------------------------------------------------------------- */
void gst_queue_array_push_tail(GstQueueArray *array, gpointer data)
{
  guint length = array->length;
  guint size = array->size;
  guint tail;

  if ( length == size )
  {
    size = (3 * size) >> 1;
    if ( array->tail != 0 )
    {
      /* wrapped ring: linearize [head..end] + [0..tail) into a fresh buffer */
      char *new_array = (char *)g_malloc0_n(size, ELEM_SIZE);
      guint head = array->head;
      guint tail_bytes = ELEM_SIZE * (array->size - head);  /* head run     */
      guint head_bytes = ELEM_SIZE * head;                  /* wrapped run  */
      gpointer *new_ptr;
      memcpy(new_array, (char *)array->array + head_bytes, tail_bytes);
      memcpy(&new_array[tail_bytes], array->array, head_bytes);
      new_ptr = (gpointer *)new_array;
      g_free(array->array);
      array->array = new_ptr;
      array->head = 0;
    }
    else
    {
      array->array = (gpointer *)g_realloc_n(array->array, size, ELEM_SIZE);
    }
    array->tail = array->size;    /* old size == element count present */
    array->size = size;
    length = array->length;
  }
  tail = array->tail;
  array->array[tail] = data;
  array->tail = (tail + 1) % size;
  array->length = length + 1;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : gst_queue_array_is_empty
 * ADDRESS  : 0x0045a0fc .. 0x0045a10b   (IDA ea 0x45a0fc)
 * SOURCE   : TwcQueueArray.c:106
 * SUMMARY  : TRUE when no elements are queued.
 * ------------------------------------------------------------------------- */
gboolean gst_queue_array_is_empty(GstQueueArray *array)
{
  return array->length == 0;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : gst_queue_array_clear
 * ADDRESS  : 0x0045a10c .. 0x0045a11b   (IDA ea 0x45a10c)
 * SOURCE   : TwcQueueArray.c:112
 * SUMMARY  : Free the element buffer only (struct stays; as recovered -- note
 *            length/head/tail are NOT reset here).
 * ------------------------------------------------------------------------- */
void gst_queue_array_clear(GstQueueArray *array)
{
  g_free(array->array);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : gst_queue_array_free
 * ADDRESS  : 0x0045a11c .. 0x0045a13b   (IDA ea 0x45a11c)
 * SOURCE   : TwcQueueArray.c:118
 * SUMMARY  : Free the element buffer and the struct.
 * ------------------------------------------------------------------------- */
void gst_queue_array_free(GstQueueArray *array)
{
  g_free(array->array);
  g_free(array);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : gst_queue_array_drop_element
 * ADDRESS  : 0x0045a13c .. 0x0045a370   (IDA ea 0x45a13c)
 * SOURCE   : TwcQueueArray.c:125
 * SUMMARY  : Remove element at absolute ring index `idx` by shifting the run
 *            it sits in.  g_assert()s guard the three legal regions
 *            (interior of the contiguous interval; wrapped split runs) with
 *            their original file/line strings.  Control flow is normalized
 *            from the decompiler's goto soup to structured form; all stores
 *            and assertion sites are preserved (paths re-labeled).
 * ------------------------------------------------------------------------- */
void gst_queue_array_drop_element(GstQueueArray *array, guint idx)
{
  guint head = array->head;
  guint size = array->size;
  guint last = (size + array->tail - 1) % size;   /* last occupied index */
  guint length = array->length;
  guint tail;

  if ( length == 0 )
  {
    g_assertion_message_expr(0, "../I2jGstLib/TwcQueueArray.c", 131,
        "gst_queue_array_drop_element", "array->length > 0");
  }
  if ( head == idx )
  {
    /* drop from the head side */
    array->head = (head + 1) % size;
    array->length = length - 1;
    return;
  }
  if ( last == idx )
  {
    /* drop from the tail side */
    array->tail = last;
    array->length = length - 1;
    return;
  }
  if ( (int)head < (int)last )
  {
    /* contiguous interval: idx must lie strictly inside */
    if ( head < idx && last > idx )
    {
      memmove(&array->array[idx], &array->array[idx + 1],
              ELEM_SIZE * (last - idx));
      array->tail = (array->size + array->tail - 1) % array->size;
      --array->length;
      return;
    }
    g_assertion_message_expr(0, "../I2jGstLib/TwcQueueArray.c", 152,
        "gst_queue_array_drop_element",
        "(guint) first_item_index < idx && idx < (guint) last_item_index");
  }
  else if ( !(head > last) )
  {
    /* head == last with length > 0 cannot happen: first <= last must hold */
    g_assertion_message_expr(0, "../I2jGstLib/TwcQueueArray.c", 163,
        "gst_queue_array_drop_element", "first_item_index > last_item_index");
  }
  if ( last > idx )
  {
    /* idx in the wrapped (low) run [0..last]: shift that run left */
    memmove(&array->array[idx], &array->array[idx + 1], ELEM_SIZE * (last - idx));
    tail = array->tail;
    if ( tail != 0 )
    {
      array->tail = tail - 1;
      --array->length;
      return;
    }
    g_assertion_message_expr(0, "../I2jGstLib/TwcQueueArray.c", 170,
        "gst_queue_array_drop_element", "array->tail > 0");
  }
  else if ( head < idx )
  {
    /* idx in the high run (head..size): shift [head..idx) one slot up */
    guint copy_bytes = ELEM_SIZE * (idx - head);
    guint new_head;
    memmove(&array->array[head + 1], &array->array[head], copy_bytes);
    new_head = array->head + 1;
    array->head = new_head;
    if ( new_head < array->size )
    {
      --array->length;
      return;
    }
    g_assertion_message_expr(0, "../I2jGstLib/TwcQueueArray.c", 183,
        "gst_queue_array_drop_element", "array->head < array->size");
  }
  else
  {
    /* idx fell in the free gap between tail and head */
    g_assertion_message(0, "../I2jGstLib/TwcQueueArray.c", 188,
        "gst_queue_array_drop_element", 0);
    /* unreached; the compiler tail-merged the next function's entry here
     * (gst_queue_array_find follows at 0x45a370) */
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : gst_queue_array_find
 * ADDRESS  : 0x0045a370 .. 0x0045a413   (IDA ea 0x45a370)
 * SOURCE   : TwcQueueArray.c:192
 * SUMMARY  : Locate an element: with func == NULL compare pointers directly,
 *            else use the comparator.  Returns the absolute ring index or
 *            (guint)-1.
 * ------------------------------------------------------------------------- */
guint gst_queue_array_find(GstQueueArray *array, GCompareFunc func, gpointer data)
{
  guint length, size, i;

  if ( func == NULL )
  {
    length = array->length;
    if ( length != 0 )
    {
      guint head = array->head;
      size = array->size;
      guint ix = head % size;
      if ( array->array[ix] == data )
        return ix;
      for ( i = head + 1; i != head + length; ++i )
      {
        ix = i % size;
        if ( array->array[ix] == data )
          return ix;
      }
    }
    return (guint)-1;
  }
  if ( array->length == 0 )
    return (guint)-1;
  i = 0;
  while ( func(array->array[(i + array->head) % array->size], data) != 0 )
  {
    if ( array->length <= ++i )
      return (guint)-1;
  }
  return (i + array->head) % array->size;
}
