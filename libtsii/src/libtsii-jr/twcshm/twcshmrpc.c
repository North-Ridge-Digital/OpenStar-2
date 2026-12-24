/* twcshmrpc.c -- original: i2jr\pc\src\i2jr_libtsii\twcshm\twcshmrpc.c (compiled as C).
 * Addresses: libtsii-jr.dll. Evidence: decomp_native/libtsii-jr/by_module/TwcShmRpc.c;
 * cross-reference G:\I2jPipeline\src\TwcShmRpc.c.
 */
#include <stdlib.h>
#include <string.h>
#include "twcshmrpc.h"

/* 0x100148C0 */
void TwcShmRpcLe_Unlink(TwcShmRpcLe_s* self)
{
    TwcShmRpcLe_s* next = self->next;
    TwcShmRpcLe_s* prev = self->prev;
    next->prev = prev;
    prev->next = next;
}

/* 0x10014920 */
void TwcShmRqPool_Init(TwcShmRqPool* self)
{
    memset(self, 0, sizeof(TwcShmRqPool));
}

/* 0x10014980 */
void TwcShmRqPool_Destroy(TwcShmRqPool* self)
{
    TwcShmRpcRqLe_s* rq;
    for (rq = self->free; rq != NULL; rq = self->free)
    {
        self->free = (TwcShmRpcRqLe_s*)rq->links.next;
        free(rq);
    }
}

/* 0x10014A10. Reuses a free block or mallocs a new one; every allocation gets a new rqId. */
TwcShmRpcRqLe_s* TwcShmRqPool_Alloc(TwcShmRqPool* self)
{
    TwcShmRpcRqLe_s* rq = self->free;
    if (rq != NULL)
    {
        self->free = (TwcShmRpcRqLe_s*)rq->links.next;
    }
    else
    {
        rq = (TwcShmRpcRqLe_s*)malloc(sizeof(TwcShmRpcRqLe_s));
        ++self->mallocs;
    }
    rq->rq.base.rqId = ++self->rqId;    /* no NULL check, as in the original */
    return rq;
}

/* 0x10014AE0 */
void TwcShmRqPool_Free(TwcShmRqPool* self, TwcShmRpcRqLe_s* rq)
{
    rq->links.next = &self->free->links;
    self->free = rq;
}

/* 0x10014B30. rq is a NULL-terminated chain from FindMatchingRqs. */
void TwcShmRqPool_FreeSList(TwcShmRqPool* self, TwcShmRpcRqLe_s* rq)
{
    TwcShmRpcRqLe_s* last;
    if (rq == NULL)
        return;
    for (last = rq; last->links.next != NULL; last = (TwcShmRpcRqLe_s*)last->links.next)
        ;
    last->links.next = &self->free->links;
    self->free = rq;
}

/* 0x10014BA0 */
int TwcShmRqPool_GetFreeSize(TwcShmRqPool* self)
{
    int n = 0;
    TwcShmRpcRqLe_s* rq;
    for (rq = self->free; rq != NULL; rq = (TwcShmRpcRqLe_s*)rq->links.next)
        ++n;
    return n;
}

/* 0x10014C10 */
void TwcShmRpcActiveRqMgr_Init(TwcShmRpcActiveRqMgr* self)
{
    self->head.prev = &self->head;
    self->head.next = &self->head;
}

/* 0x10014C60. Appends at the tail. */
void TwcShmRpcActiveRqMgr_ActivateRq(TwcShmRpcActiveRqMgr* self, TwcShmRpcRqLe_s* rq)
{
    TwcShmRpcLe_s* pred = self->head.prev;
    rq->links.next = &self->head;
    rq->links.prev = pred;
    pred->next = &rq->links;
    self->head.prev = &rq->links;
}

/* 0x10014CD0. Match on rqId and, if clientId is non-NULL, on clientId; dq unlinks the hit. */
TwcShmRpcRqLe_s* TwcShmRpcActiveRqMgr_FindRq(TwcShmRpcActiveRqMgr* self, int rqId, unsigned char* clientId, int dq)
{
    TwcShmRpcLe_s* le;
    for (le = self->head.next; ; le = le->next)
    {
        TwcShmRpcRqLe_s* rq = (TwcShmRpcRqLe_s*)le;
        if (le == &self->head)
            return NULL;
        if (rq->rq.base.rqId == rqId && (clientId == NULL || rq->rq.base.clientId == clientId))
            break;
    }
    if (dq)
        TwcShmRpcLe_Unlink(le);
    return (TwcShmRpcRqLe_s*)le;
}

/* 0x10014D90. Unlinks every match into a NULL-terminated chain (through links.next). */
TwcShmRpcRqLe_s* TwcShmRpcActiveRqMgr_FindMatchingRqs(TwcShmRpcActiveRqMgr* self, unsigned char* userData,
                                                       int (__cdecl *MatchFn)(unsigned char*, TwcShmRpcRqLe_s*))
{
    TwcShmRpcLe_s* head = NULL;
    TwcShmRpcLe_s* tail = NULL;
    TwcShmRpcLe_s* le;
    TwcShmRpcLe_s* le_next;
    for (le = self->head.next; le != &self->head; le = le_next)
    {
        le_next = le->next;
        if (MatchFn(userData, (TwcShmRpcRqLe_s*)le))
        {
            TwcShmRpcLe_Unlink(le);
            le->next = NULL;
            if (head != NULL)
                tail->next = le;
            else
                head = le;
            tail = le;
        }
    }
    return (TwcShmRpcRqLe_s*)head;
}

/* 0x10014E80 */
int TwcShmRpcActiveRqMgr_GetSize(TwcShmRpcActiveRqMgr* self)
{
    int n = 0;
    TwcShmRpcLe_s* le;
    for (le = self->head.next; le != &self->head; le = le->next)
        ++n;
    return n;
}
