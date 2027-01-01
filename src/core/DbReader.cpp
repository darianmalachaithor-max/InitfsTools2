#include "DbReader.h"
#include <stdexcept>
#include <utility>

DbReader::DbReader(std::istream& stream,
    std::shared_ptr<IDeobfuscator> deobfuscator)
    : NativeReader(stream, std::move(deobfuscator))
{
}

DbObjectPtr DbReader::readDbObject()
{
    std::string name;
    DbValue val = readDbValue(name);
    if (auto* ptr = std::get_if<DbObjectPtr>(&val))
        return *ptr;
    return nullptr;
}

DbValue DbReader::readDbValue(std::string& outName)
{
    outName.clear();
    uint8_t tmp = readByte();

    DbType objType = static_cast<DbType>(tmp & 0x1F);
    if (objType == DbType::Invalid)
        return std::monostate{};

    auto readContainerBounds = [this]() {
        int64_t size = read7BitEncodedLong();
        int64_t start = position();
        if (size < 1 || start < 0 || start > length() ||
            size > length() - start)
        {
            throw std::runtime_error("Invalid DB container size");
        }
        return std::pair{ size, start };
    };

    // If bit 7 is NOT set, a name follows
    if ((tmp & 0x80) == 0)
        outName = readNullTerminatedString();

    switch (objType)
    {
    case DbType::List:
    {
        const auto [size, offset] = readContainerBounds();
        auto obj = DbObject::createList();
        while (position() - offset < size)
        {
            std::string childName;
            DbValue child = readDbValue(childName);
            if (position() - offset > size)
                throw std::runtime_error("DB list exceeds its declared size");
            if (std::holds_alternative<std::monostate>(child)) break;
            obj->add(std::move(child));
        }
        return obj;
    }

    case DbType::Object:
    {
        const auto [size, offset] = readContainerBounds();
        auto obj = DbObject::createObject();
        while (position() - offset < size)
        {
            std::string childName;
            DbValue child = readDbValue(childName);
            if (position() - offset > size)
                throw std::runtime_error("DB object exceeds its declared size");
            if (std::holds_alternative<std::monostate>(child)) break;
            obj->addValue(childName, std::move(child));
        }
        return obj;
    }

    case DbType::Boolean:   return readByte() == 1;
    case DbType::String:
    {
        int32_t size = read7BitEncodedInt();
        if (size < 0)
            throw std::runtime_error("Invalid DB string size");
        int64_t start = position();
        std::string value = readSizedString(size);
        if (position() < 0 || position() - start != size)
            throw std::runtime_error("Truncated DB string");
        return value;
    }
    case DbType::Int:       return readInt();
    case DbType::Long:      return readLong();
    case DbType::Float:     return readFloat();
    case DbType::Double:    return readDouble();
    case DbType::Guid:      return readGuid();
    case DbType::Sha1:      return readSha1();
    case DbType::ByteArray:
    {
        int32_t size = read7BitEncodedInt();
        if (size < 0)
            throw std::runtime_error("Invalid DB byte array size");
        std::vector<uint8_t> value = readBytes(size);
        if (value.size() != static_cast<size_t>(size))
            throw std::runtime_error("Truncated DB byte array");
        return value;
    }

    default:
        throw std::runtime_error("Unsupported DB value type");
    }
}