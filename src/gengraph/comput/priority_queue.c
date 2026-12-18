#include "priority_queue.h"


/*
  On ne fournit ici qu'un setInt basique. L'intérêt de pouvoir en
  définir un plus sophistiqué est qu'on pourrait sauvegarder les
  indices. Cela permettrait, avec l'algorithme de Dijkstra, de faire un
  upgrade sur les sommets dont la distance a diminué, plutôt que de
  devoir les ajouter plusieurs fois à la file.
*/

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

void free_PQIntBasic(PriorityQueue(int) * pq)
{ free(pq->queue.data); }


void PQ_Upgrade_(PriorityQueue(void) * pq, size_t pos, void const * val)
{
  ++pos;
  while (pos > 1 && pq->fcmp(val, pq->getValue(pq->queue.data, (pos >> 1) - 1), pq->extra)) {
    pq->setValue(pq, pos - 1, pq->getValue(pq->queue.data, (pos >> 1) - 1));
    pos >>= 1;
  }
  pq->setValue(pq, pos - 1, val);
}

void PQ_Downgrade_(PriorityQueue(void) * pq, size_t pos, void const * val)
{
  ++pos;
  while (pos << 1 <= pq->queue.len) {
    if (pos << 1 < pq->queue.len &&
        pq->fcmp(pq->getValue(pq->queue.data, pos << 1), pq->getValue(pq->queue.data, (pos << 1) - 1), pq->extra)) {
      if (pq->fcmp(val, pq->getValue(pq->queue.data, pos << 1), pq->extra)) {
        break;
      }
      pq->setValue(pq, pos - 1, pq->getValue(pq->queue.data, pos << 1));
      pos = (pos << 1) + 1;
    } else if (pq->fcmp(val, pq->getValue(pq->queue.data, (pos << 1) - 1), pq->extra)) {
      break;
    } else {
      pq->setValue(pq, pos - 1, pq->getValue(pq->queue.data, (pos << 1) - 1));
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
