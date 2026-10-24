#pragma once
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <vector>

struct File
{
    std::mutex mtx;
    std::shared_ptr<std::vector<uint8_t>> data;
    std::vector<bool> filled;
    size_t filledCount = 0;
};

class FileCollector
{
public:
    void CollectFile(uint32_t fileId, size_t fileSize)
    {
        auto f = std::make_shared<File>();
        f->data = std::make_shared<std::vector<uint8_t>>(fileSize);
        f->filled.resize(fileSize, false);

        std::unique_lock<std::shared_mutex> lock(filesMtx_);
        files_[fileId] = f;
    }

    bool OnNewChunk(uint32_t fileId, size_t pos, std::vector<uint8_t> &&chunk)
    {
        auto f = Find(fileId);
        if (!f)
            return false;
        std::lock_guard<std::mutex> lock(f->mtx);

        size_t size = f->data->size();
        if (pos > size || chunk.size() > size - pos)
            return false;

        for (size_t i = 0; i < chunk.size(); i++)
        {
            if (!f->filled[pos + i])
            {
                (*f->data)[pos + i] = chunk[i];
                f->filled[pos + i] = true;
                f->filledCount++;
            }
        }
        return true;
    }

    bool IsComplete(uint32_t fileId)
    {
        auto f = Find(fileId);
        if (!f)
            return false;
        std::lock_guard<std::mutex> lock(f->mtx);
        return f->filledCount == f->data->size();
    }

    bool GetFile(uint32_t fileId, size_t offset, size_t len, uint8_t *out)
    {
        auto f = Find(fileId);
        if (!f)
            return false;
        std::lock_guard<std::mutex> lock(f->mtx);

        size_t size = f->data->size();
        if (offset > size || len > size - offset)
            return false;

        if (f->filledCount != size)
        {
            for (size_t i = offset; i < offset + len; i++)
                if (!f->filled[i])
                    return false;
        }

        memcpy(out, f->data->data() + offset, len);
        return true;
    }

    std::shared_ptr<const std::vector<uint8_t>> GetFile(uint32_t fileId)
    {
        auto f = Find(fileId);
        if (!f)
            return nullptr;
        std::lock_guard<std::mutex> lock(f->mtx);
        if (f->filledCount != f->data->size())
            return nullptr;
        return f->data;
    }

private:
    std::shared_ptr<File> Find(uint32_t fileId)
    {
        std::shared_lock<std::shared_mutex> lock(filesMtx_);
        auto it = files_.find(fileId);
        if (it == files_.end())
            return nullptr;
        return it->second;
    }

    std::unordered_map<uint32_t, std::shared_ptr<File>> files_;
    std::shared_mutex filesMtx_;
};