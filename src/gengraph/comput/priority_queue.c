#include "priority_queue.h"
#include "sort.h"


static void const * PQ_GetIntValue(void const * data, size_t pos)
{
  int const * intData = data;
  return &intData[pos];
}

static void PQ_SetIntValue(PriorityQueue(void) * pq, size_t pos, void const * val)
{
  int * data = pq->queue.data;
  int const * intVal = val;
  data[pos] = *intVal;
}

PriorityQueue(int) new_PQIntBasic(int (* fcmp)(void const * val1, void const * val2, void * extra))
{
  return (PriorityQueue(int)){
    .fcmp = fcmp,
    .getValue = PQ_GetIntValue,
    .setValue = PQ_SetIntValue,
  };
}


static void PQ_SetIntValue_IC(PriorityQueue(void) * pq, size_t pos, void const * val)
{
  int * data = pq->queue.data;
  int const * intVal = val;
  data[pos] = *intVal;
  pq_extra_ic * extra = pq->extra;
  extra->indices[*intVal] = pos;
}

static int fcmp_ic(void const * up, void const * vp, void * extra)
{
  int const * u = up, * v = vp;
  pq_extra_ic * e = extra;
  return dblcmp(e->costs[*u], e->costs[*v]);
}

PriorityQueue(int) new_PQIntIC(pq_extra_ic * ic)
{
  return (PriorityQueue(int)){
    .fcmp = fcmp_ic,
    .getValue = PQ_GetIntValue,
    .setValue = PQ_SetIntValue_IC,
    .extra = ic,
  };
}


void PQ_Upgrade_(PriorityQueue(void) * pq, size_t pos, void const * val)
{
  void const * tmp;
  ++pos;
  while (pos > 1 && (tmp = pq->getValue(pq->queue.data, (pos >> 1) - 1), pq->fcmp(val, tmp, pq->extra) < 0)) {
    pq->setValue(pq, pos - 1, tmp);
    pos >>= 1;
  }
  pq->setValue(pq, pos - 1, val);
}

void PQ_Downgrade_(PriorityQueue(void) * pq, size_t pos, void const * val)
{
  void const * tmp1, * tmp2;
  ++pos;
  while (pos << 1 <= pq->queue.len) {
    tmp1 = pq->getValue(pq->queue.data, (pos << 1) - 1);
    if (pos << 1 < pq->queue.len &&
        (tmp2 = pq->getValue(pq->queue.data, pos << 1), pq->fcmp(tmp2, tmp1, pq->extra) < 0)) {
      if (pq->fcmp(val, tmp2, pq->extra) < 0) {
        break;
      }
      pq->setValue(pq, pos - 1, tmp2);
      pos = (pos << 1) + 1;
    } else if (pq->fcmp(val, tmp1, pq->extra) < 0) {
      break;
    } else {
      pq->setValue(pq, pos - 1, tmp1);
      pos <<= 1;
    }
  }
  pq->setValue(pq, pos - 1, val);
}

void PQ_Push_(PriorityQueue(void) * pq, void const * val, size_t itemSize)
{
  ++pq->queue.len;
  dynarr_grow_(&pq->queue, itemSize);
  PQ_Upgrade_(pq, pq->queue.len - 1, val);
}

void PQ_Pop_(PriorityQueue(void) * pq, size_t itemSize)
{
  hm_byte item[itemSize];
  memcpy(item, pq->getValue(pq->queue.data, pq->queue.len - 1), itemSize);
  dynarr_pop_(&pq->queue, itemSize);
  if (pq->queue.len > 0) {
    PQ_Downgrade_(pq, 0, item);
  }
}
