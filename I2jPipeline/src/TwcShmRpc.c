/* TwcShmRpc.c
 * ============================================================================
 * TwcShm RPC request bookkeeping (I2JR_libtsii/TwcShm).
 *
 * Purpose in the pipeline: allocator + in-flight registry for shared-memory
 * RPC requests (TwcShmRpcRqLe blocks carrying the TwcShmRpcRq wire union:
 * echo/timer/play-file/switch-program commands from I2jPipelineUtil and PRC
 * clients).  TwcShmRqPool recycles 0x134-byte request blocks through a
 * singly-linked free list and stamps each allocation with a fresh rqId;
 * TwcShmRpcActiveRqMgr keeps active requests on a circular doubly-linked
 * list (sentinel `head`) keyed by rqId + optional clientId, and can batch
 * unlink all requests matching a predicate into a temporary slist chain.
 *
 * Key data structures (all DWARF-exact, see include/TwcShmRpc.h):
 *   TwcShmRpcLe (8 B), TwcShmRpcRqLe (308 B), TwcShmRqPool (12 B),
 *   TwcShmRpcActiveRqMgr (8 B).
 *
 * Traceability: binary I2JPipeline.exe, CU
 * ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c, 12 functions at
 * 0x004056bc..0x00405895.  Original header: TwcShmRpc.h (DWARF decl lines
 * 174..255).  Note the free list threads through `links.next` (offset 0 of
 * TwcShmRpcRqLe), so a queued-free block's `rq` payload is dead.
 * ============================================================================
 */

#include <stdlib.h>   /* malloc, free */
#include <string.h>   /* memset */
#include "TwcShmRpc.h"

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcShmRpcLe_Unlink
 * ADDRESS  : 0x004056bc .. 0x004056cb   (IDA ea 0x4056bc)
 * SOURCE   : TwcShmRpc.c:15
 * SUMMARY  : Splice a node out of its doubly-linked ring (no ownership).
 * ------------------------------------------------------------------------- */
void TwcShmRpcLe_Unlink(TwcShmRpcLe *self)
{
  TwcShmRpcLe *next = self->next;
  TwcShmRpcLe *prev = self->prev;
  next->prev = prev;
  prev->next = next;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcShmRqPool_Init
 * ADDRESS  : 0x004056cc .. 0x004056dc   (IDA ea 0x4056cc)
 * SOURCE   : TwcShmRpc.c:31
 * SUMMARY  : Clear the pool (free list empty, rqId/mallocs zero).
 * ------------------------------------------------------------------------- */
void TwcShmRqPool_Init(TwcShmRqPool *self)
{
  memset(self, 0, sizeof(TwcShmRqPool));
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcShmRqPool_Destroy
 * ADDRESS  : 0x004056dc .. 0x00405703   (IDA ea 0x4056dc)
 * SOURCE   : TwcShmRpc.c:39
 * SUMMARY  : Free every recycled block on the free list (blocks live on the
 *            heap even while recycled).
 * ------------------------------------------------------------------------- */
void TwcShmRqPool_Destroy(TwcShmRqPool *self)
{
  TwcShmRpcRqLe *block;
  for ( block = self->free; self->free != NULL; block = self->free )
  {
    self->free = (TwcShmRpcRqLe *)block->links.next;
    free(block);
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcShmRqPool_Alloc
 * ADDRESS  : 0x00405704 .. 0x00405746   (IDA ea 0x405704)
 * SOURCE   : TwcShmRpc.c:53
 * SUMMARY  : Pop a recycled block (or malloc a fresh 0x134-byte one and bump
 *            the `mallocs` leak counter) and stamp rq.base.rqId with the
 *            next monotonic id.
 * ------------------------------------------------------------------------- */
TwcShmRpcRqLe *TwcShmRqPool_Alloc(TwcShmRqPool *self)
{
  TwcShmRpcRqLe *result;
  int rqId;

  result = self->free;
  if ( self->free != NULL )
  {
    self->free = (TwcShmRpcRqLe *)result->links.next;   /* pop free list */
  }
  else
  {
    result = (TwcShmRpcRqLe *)malloc(0x134);            /* sizeof(TwcShmRpcRqLe) = 308 */
    ++self->mallocs;
  }
  rqId = self->rqId + 1;
  self->rqId = rqId;
  result->rq.base.rqId = rqId;
  return result;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcShmRqPool_Free
 * ADDRESS  : 0x00405748 .. 0x00405757   (IDA ea 0x405748)
 * SOURCE   : TwcShmRpc.c:78
 * SUMMARY  : Push one block back onto the free list (links.next = old head;
 *            `free` head pointer aliases the block itself in the DWARF
 *            rendering).
 * ------------------------------------------------------------------------- */
void TwcShmRqPool_Free(TwcShmRqPool *self, TwcShmRpcRqLe *rq)
{
  rq->links.next = (TwcShmRpcLe *)self->free;
  self->free = rq;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcShmRqPool_FreeSList
 * ADDRESS  : 0x00405758 .. 0x0040577c   (IDA ea 0x405758)
 * SOURCE   : TwcShmRpc.c:87
 * SUMMARY  : Push a whole singly-linked chain (terminated by links.next ==
 *            NULL, as produced by TwcShmRpcActiveRqMgr_FindMatchingRqs) back
 *            onto the free list in one splice.
 * ------------------------------------------------------------------------- */
void TwcShmRqPool_FreeSList(TwcShmRqPool *self, TwcShmRpcRqLe *rq)
{
  TwcShmRpcRqLe *i;

  if ( rq != NULL )
  {
    for ( i = rq; i->links.next != NULL; i = (TwcShmRpcRqLe *)i->links.next )
      ;                                              /* find chain tail */
    i->links.next = (TwcShmRpcLe *)self->free;       /* tail -> old head  */
    self->free = rq;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcShmRqPool_GetFreeSize
 * ADDRESS  : 0x0040577c .. 0x00405791   (IDA ea 0x40577c)
 * SOURCE   : TwcShmRpc.c:101
 * SUMMARY  : Count of recycled blocks currently on the free list.
 * ------------------------------------------------------------------------- */
int TwcShmRqPool_GetFreeSize(TwcShmRqPool *self)
{
  TwcShmRpcRqLe *free_rq;
  int count;

  free_rq = self->free;
  for ( count = 0; free_rq != NULL; free_rq = (TwcShmRpcRqLe *)free_rq->links.next )
    ++count;
  return count;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcShmRpcActiveRqMgr_Init
 * ADDRESS  : 0x00405794 .. 0x0040579e   (IDA ea 0x405794)
 * SOURCE   : TwcShmRpc.c:120
 * SUMMARY  : Initialize the circular sentinel (empty list points to itself).
 * ------------------------------------------------------------------------- */
void TwcShmRpcActiveRqMgr_Init(TwcShmRpcActiveRqMgr *self)
{
  self->head.prev = &self->head;
  self->head.next = &self->head;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcShmRpcActiveRqMgr_ActivateRq
 * ADDRESS  : 0x004057a0 .. 0x004057b6   (IDA ea 0x4057a0)
 * SOURCE   : TwcShmRpc.c:133
 * SUMMARY  : Insert a request at the tail of the active ring (before the
 *            sentinel).
 * ------------------------------------------------------------------------- */
void TwcShmRpcActiveRqMgr_ActivateRq(TwcShmRpcActiveRqMgr *self, TwcShmRpcRqLe *rq)
{
  TwcShmRpcLe *prev = self->head.prev;
  rq->links.next = &self->head;
  rq->links.prev = prev;
  prev->next = &rq->links;
  self->head.prev = &rq->links;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcShmRpcActiveRqMgr_FindRq
 * ADDRESS  : 0x004057b8 .. 0x0040580b   (IDA ea 0x4057b8)
 * SOURCE   : TwcShmRpc.c:151
 * SUMMARY  : Find first request with matching rqId (and, when clientId is
 *            non-NULL, matching clientId).  With dq != 0 the hit is
 *            unlinked from the ring before returning.  NULL when absent.
 * ------------------------------------------------------------------------- */
TwcShmRpcRqLe *TwcShmRpcActiveRqMgr_FindRq(
    TwcShmRpcActiveRqMgr *self, int rqId, unsigned char *clientId, int dq)
{
  TwcShmRpcRqLe *result;
  TwcShmRpcLe *next;
  TwcShmRpcLe *prev;

  result = (TwcShmRpcRqLe *)self->head.next;
  if ( clientId == NULL )
  {
    /* match by rqId only */
    while ( (TwcShmRpcLe *)result != &self->head )
    {
      next = result->links.next;
      if ( result->rq.base.rqId == rqId )
        goto found;
      result = (TwcShmRpcRqLe *)result->links.next;
    }
    return NULL;
  }
  /* match by rqId + clientId */
  if ( (TwcShmRpcLe *)result == &self->head )
    return NULL;
  while ( 1 )
  {
    next = result->links.next;
    if ( result->rq.base.rqId == rqId && result->rq.base.clientId == clientId )
      break;
    result = (TwcShmRpcRqLe *)result->links.next;
    if ( (TwcShmRpcLe *)next == &self->head )
      return NULL;
  }
found:
  if ( dq != 0 )
  {
    /* dequeue: unlink `result` (`next`/`prev` are its live neighbours;
     * the raw output spelled this next->head.prev / prev->next = &next->head
     * through mis-typed casts -- same stores) */
    prev = result->links.prev;
    next->prev = prev;
    prev->next = next;
  }
  return result;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcShmRpcActiveRqMgr_FindMatchingRqs
 * ADDRESS  : 0x0040580c .. 0x0040587e   (IDA ea 0x40580c)
 * SOURCE   : TwcShmRpc.c:187
 * SUMMARY  : Unlink every request for which MatchFn(userData, rq) != 0 and
 *            chain the hits into a temporary singly-linked list (threaded
 *            through links.next, NULL-terminated) for TwcShmRqPool_FreeSList.
 *            Returns the chain head (NULL if nothing matched).  The raw
 *            decompiler output aliases the sentinel bookkeeping through a
 *            union-typed `next` variable; the pointer semantics are as
 *            written below (INFERRED renaming only -- same stores).
 * ------------------------------------------------------------------------- */
TwcShmRpcRqLe *TwcShmRpcActiveRqMgr_FindMatchingRqs(
    TwcShmRpcActiveRqMgr *self, unsigned char *userData,
    TwcShmRpcRqMatchFn MatchFn)
{
  TwcShmRpcRqLe *cur;
  TwcShmRpcLe **prev_next;      /* where to chain the next hit */
  TwcShmRpcRqLe *head;
  TwcShmRpcRqLe *next_rq;

  cur = (TwcShmRpcRqLe *)self->head.next;
  prev_next = NULL;
  head = NULL;
  while ( (TwcShmRpcLe *)cur != &self->head )
  {
    next_rq = (TwcShmRpcRqLe *)cur->links.next;
    if ( MatchFn(userData, cur) != 0 )
    {
      TwcShmRpcLe *succ = cur->links.next;
      TwcShmRpcLe *pred = cur->links.prev;
      succ->prev = pred;                 /* unlink from active ring */
      pred->next = succ;
      cur->links.next = NULL;            /* terminate as slist node */
      if ( head == NULL )
      {
        prev_next = &cur->links.next;
        head = cur;
        cur = next_rq;
        continue;
      }
      *prev_next = (TwcShmRpcLe *)cur;
      prev_next = &cur->links.next;
    }
    cur = next_rq;
  }
  return head;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcShmRpcActiveRqMgr_GetSize
 * ADDRESS  : 0x00405880 .. 0x00405895   (IDA ea 0x405880)
 * SOURCE   : TwcShmRpc.c:225
 * SUMMARY  : Count of active requests (walks to the sentinel).
 * ------------------------------------------------------------------------- */
int TwcShmRpcActiveRqMgr_GetSize(TwcShmRpcActiveRqMgr *self)
{
  TwcShmRpcLe *cur;
  int count;

  cur = self->head.next;
  for ( count = 0; cur != &self->head; cur = cur->next )
    ++count;
  return count;
}
