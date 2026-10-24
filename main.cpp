#include "filecollector/FileCollector.h"
#include <cstdio>

int main(void)
{
    FileCollector fc;
    fc.CollectFile(1, 10);
    fc.OnNewChunk(1, 3, {4, 5, 6, 7, 8, 9, 10});
    fc.OnNewChunk(1, 0, {1, 2, 3, 4});

    uint8_t buf[4];
    if (fc.GetFile(1, 3, 4, buf))
    {
        printf("bytes 3-7: ");
        for (uint8_t b : buf)
            printf("%d ", b);
        printf("\n");
    }

    auto file = fc.GetFile(1);
    if (file)
    {
        printf("file:   ");
        for (uint8_t b : *file)
            printf("%d ", b);
        printf("\n");
    }
    else
    {
        printf("file not completed\n");
    }

    return 0;
}