#include <gtest/gtest.h>
#include "filecollector/FileCollector.h"
#include <thread>

TEST(FileCollector, ChunksOutOfOrder)
{
    FileCollector fc;
    fc.CollectFile(1, 10);
    fc.OnNewChunk(1, 5, {5, 6, 7, 8, 9});
    fc.OnNewChunk(1, 0, {0, 1, 2, 3, 4});

    EXPECT_TRUE(fc.IsComplete(1));

    uint8_t buf[10];
    ASSERT_TRUE(fc.GetFile(1, 0, 10, buf));
    for (int i = 0; i < 10; i++)
        EXPECT_EQ(buf[i], i);
}

TEST(FileCollector, DuplicateChunk)
{
    FileCollector fc;
    fc.CollectFile(1, 10);
    fc.OnNewChunk(1, 0, {1, 2, 3, 4, 5});
    fc.OnNewChunk(1, 0, {1, 2, 3, 4, 5});
    ASSERT_FALSE(fc.IsComplete(1));
}

TEST(FileCollector, OverlappingChunks)
{
    FileCollector fc;
    fc.CollectFile(1, 10);
    fc.OnNewChunk(1, 0, {1, 2, 3, 4});
    fc.OnNewChunk(1, 3, {4, 5, 6, 7, 8, 9, 10});
    uint8_t buff[10];
    ASSERT_TRUE(fc.GetFile(1, 0, 10, buff));

    for (size_t i = 0; i < 10; i++)
    {
        EXPECT_EQ(buff[i], i + 1);
    }

    EXPECT_TRUE(fc.IsComplete(1));
}

TEST(FileCollector, ChunkOutOfBounds)
{
    FileCollector fc;
    fc.CollectFile(1, 5);
    EXPECT_FALSE(fc.OnNewChunk(1, 3, {1, 2, 3}));
    uint8_t buff[2];
    EXPECT_FALSE(fc.GetFile(1, 3, 2, buff));
}

TEST(FileCollector, ReadWithHole)
{
    FileCollector fc;
    fc.CollectFile(1, 10);
    fc.OnNewChunk(1, 0, {0, 1, 2, 3, 4});
    uint8_t buff[5];
    ASSERT_FALSE(fc.GetFile(1, 5, 5, buff));
}

TEST(FileCollector, ReadPartial)
{
    FileCollector fc;
    fc.CollectFile(1, 10);
    fc.OnNewChunk(1, 0, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
    uint8_t buff[4];
    EXPECT_TRUE(fc.GetFile(1, 3, 4, buff));
    std::vector<uint8_t> got(buff, buff + 4);
    EXPECT_EQ(got, (std::vector<uint8_t>{3, 4, 5, 6}));
}

TEST(FileCollector, ReadUnknownFile)
{
    FileCollector fc;
    uint8_t buff[10];
    ASSERT_FALSE(fc.GetFile(1, 0, 10, buff));
}

TEST(FileCollectorMT, ManyThreadsOneFile)
{
    const size_t fileSize = 1000;
    const size_t chunkSize = 100;
    const int threadsCount = 4;

    FileCollector fc;
    fc.CollectFile(1, fileSize);

    std::vector<std::thread> threads;
    for (int t = 0; t < threadsCount; t++)
    {
        threads.emplace_back([&]
                             {
            for (size_t pos = 0; pos < fileSize; pos += chunkSize)
            {
                std::vector<uint8_t> chunk(chunkSize);
                for (size_t i = 0; i < chunkSize; i++)
                    chunk[i] = (pos + i) % 256;
                fc.OnNewChunk(1, pos, std::move(chunk));
            } });
    }
    for (auto &th : threads)
        th.join();

    EXPECT_TRUE(fc.IsComplete(1));

    std::vector<uint8_t> buf(fileSize);
    ASSERT_TRUE(fc.GetFile(1, 0, fileSize, buf.data()));
    for (size_t i = 0; i < fileSize; i++)
        EXPECT_EQ(buf[i], i % 256);
}

TEST(FileCollectorMT, OneThreadOneFile)
{
    const size_t fileSize = 1000;
    const size_t chunkSize = 100;
    const int threadsCount = 8;

    FileCollector fc;

    std::vector<std::thread> threads;
    for (int t = 0; t < threadsCount; t++)
    {
        fc.CollectFile(t, fileSize);

        threads.emplace_back([&, t]
                             {
            for (size_t pos = 0; pos < fileSize; pos += chunkSize)
            {
                std::vector<uint8_t> chunk(chunkSize);
                for (size_t i = 0; i < chunkSize; i++)
                    chunk[i] = (pos + i + t) % 256;
                fc.OnNewChunk(t, pos, std::move(chunk));
            } });
    }
    for (auto &th : threads)
        th.join();

    std::vector<uint8_t> buf(fileSize);
    for (int t = 0; t < threadsCount; t++)
    {
        EXPECT_TRUE(fc.IsComplete(t));
        ASSERT_TRUE(fc.GetFile(t, 0, fileSize, buf.data()));
        for (size_t i = 0; i < fileSize; i++)
            EXPECT_EQ(buf[i], (i + t) % 256);
    }
}

TEST(FileCollector, GetWholeFileNoCopy)
{
    FileCollector fc;
    fc.CollectFile(1, 10);
    fc.OnNewChunk(1, 5, {5, 6, 7, 8, 9});
    fc.OnNewChunk(1, 0, {0, 1, 2, 3, 4});

    auto file = fc.GetFile(1);
    ASSERT_NE(file, nullptr);
    EXPECT_EQ(*file, (std::vector<uint8_t>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9}));
}

TEST(FileCollector, GetWholeFileIncomplete)
{
    FileCollector fc;
    fc.CollectFile(1, 10);
    fc.OnNewChunk(1, 0, {0, 1, 2, 3, 4});

    EXPECT_EQ(fc.GetFile(1), nullptr);
    EXPECT_EQ(fc.GetFile(42), nullptr);
}