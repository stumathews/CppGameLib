//
// Created by stuart on 12/26/26.
//

#ifndef CPPGAMELIB_NICEXML_H
#define CPPGAMELIB_NICEXML_H

#include <tinyxml2.h>

#include <string>
#include <string_view>
#include <vector>
#include <stdexcept>
#include <type_traits>
#include <sstream>
#include <limits>
#include <utility>

namespace gamelib
{
    class NicerXmlElement
    {
    public:

        NicerXmlElement() = default;

        explicit NicerXmlElement(tinyxml2::XMLElement* element)
            : element_(element)
        {
        }

        // --------------------------------------------------
        // Navigation
        // --------------------------------------------------

        NicerXmlElement operator[](const char* name) const
        {
            if (!element_)
                return {};

            return NicerXmlElement(
                element_->FirstChildElement(name));
        }

        std::vector<NicerXmlElement> GetChildrenByName() const
        {
            std::vector<NicerXmlElement> result;

            if (!element_)
                return result;

            for (auto* child = element_->FirstChildElement();
                 child;
                 child = child->NextSiblingElement())
            {
                result.emplace_back(child);
            }

            return result;
        }

        std::vector<NicerXmlElement> GetChildrenByName(
            const char* name) const
        {
            std::vector<NicerXmlElement> result;

            if (!element_)
                return result;

            for (auto* child = element_->FirstChildElement(name);
                 child;
                 child = child->NextSiblingElement(name))
            {
                result.emplace_back(child);
            }

            return result;
        }

        // --------------------------------------------------
        // Element information
        // --------------------------------------------------

        explicit operator bool() const
        {
            return element_ != nullptr;
        }

        const char* name() const
        {
            return element_ ? element_->Name() : "";
        }

        bool HasAttribute(const char* name) const
        {
            return element_ && element_->Attribute(name);
        }

        // --------------------------------------------------
        // Reading element values
        // --------------------------------------------------

        template<typename T>
        T ReadValueAs() const
        {
            requireElement();

            const char* value = element_->GetText();

            if (!value)
            {
                throw std::runtime_error(
                    std::string("XML element has no text: ") + name());
            }

            return convert<T>(value);
        }

        template<typename T>
        T ReadValueAs(const T& defaultValue) const
        {
            if (!element_ || !element_->GetText())
                return defaultValue;

            return ReadValueAs<T>();
        }

        // --------------------------------------------------
        // Reading attributes
        // --------------------------------------------------

        template<typename T>
        T ReadAttributeAs(const char* name) const
        {
            requireElement();

            const char* value = element_->Attribute(name);

            if (!value)
            {
                throw std::runtime_error(
                    std::string("XML attribute not found: ") + name);
            }

            return convert<T>(value);
        }

        template<typename T>
        T ReadAttributeAs(
            const char* name,
            const T& defaultValue) const
        {
            if (!HasAttribute(name))
                return defaultValue;

            return ReadAttributeAs<T>(name);
        }

        // --------------------------------------------------
        // Writing element values
        // --------------------------------------------------

        template<typename T>
        NicerXmlElement& SetValue(const T& value)
        {
            requireElement();

            const auto text = toString(value);

            element_->SetText(text.c_str());

            return *this;
        }

        // --------------------------------------------------
        // Writing attributes
        // --------------------------------------------------

        template<typename T>
        NicerXmlElement& SetAttribute(
            const char* name,
            const T& value)
        {
            requireElement();

            const auto text = toString(value);

            element_->SetAttribute(name, text.c_str());

            return *this;
        }

        void RemoveAttribute(const char* name)
        {
            requireElement();

            element_->DeleteAttribute(name);
        }

        // --------------------------------------------------
        // Creating elements
        // --------------------------------------------------

        NicerXmlElement AddChild(const char* name)
        {
            requireElement();

            auto* child = element_->InsertNewChildElement(name);

            if (!child)
                throw std::runtime_error(
                    std::string("Failed to create XML element: ") + name);

            return NicerXmlElement(child);
        }

        // --------------------------------------------------
        // Removing elements
        // --------------------------------------------------

        void remove(const char* name)
        {
            requireElement();

            auto* child = element_->FirstChildElement(name);

            if (child)
                element_->DeleteChild(child);
        }

        void RemoveChildren(const char* name)
        {
            requireElement();

            auto* child = element_->FirstChildElement(name);

            while (child)
            {
                auto* next = child->NextSiblingElement(name);

                element_->DeleteChild(child);

                child = next;
            }
        }

        void RemoveAllChildren()
        {
            requireElement();

            while (auto* child = element_->FirstChild())
                element_->DeleteChild(child);
        }

        std::vector<std::string> GetAttributes()
        {
            std::vector<std::string> attributes;
            for (auto attribute = element_->ToElement()->FirstAttribute(); attribute; attribute = attribute->Next())
            {
                const auto* name = attribute->Name();
                const auto* value = attribute->Value();
                attributes.push_back(name);
            }
            return attributes;;
        }

    private:

        tinyxml2::XMLElement* element_ = nullptr;

        void requireElement() const
        {
            if (!element_)
                throw std::runtime_error("XML element not found");
        }

        // --------------------------------------------------
        // Type conversion
        // --------------------------------------------------

        template<typename T>
        static T convert(const char* value)
        {
            if constexpr (std::is_same_v<T, std::string>)
            {
                return value;
            }
            else if constexpr (std::is_same_v<T, bool>)
            {
                const std::string v(value);

                if (v == "true" || v == "1")
                    return true;

                if (v == "false" || v == "0")
                    return false;

                throw std::runtime_error(
                    "Invalid XML boolean: " + v);
            }
            else if constexpr (std::is_integral_v<T>)
            {
                std::istringstream stream(value);
                T result{};

                if (!(stream >> result))
                    throw std::runtime_error(
                        "Invalid XML integer: " + std::string(value));

                stream >> std::ws;

                if (!stream.eof())
                    throw std::runtime_error(
                        "Invalid XML integer: " + std::string(value));

                return result;
            }
            else if constexpr (std::is_floating_point_v<T>)
            {
                std::istringstream stream(value);
                T result{};

                if (!(stream >> result))
                    throw std::runtime_error(
                        "Invalid XML number: " + std::string(value));

                stream >> std::ws;

                if (!stream.eof())
                    throw std::runtime_error(
                        "Invalid XML number: " + std::string(value));

                return result;
            }
            else
            {
                static_assert(
                    std::is_same_v<T, void>,
                    "Unsupported XML conversion type");
            }
        }

        // --------------------------------------------------
        // String conversion
        // --------------------------------------------------

        template<typename T>
        static std::string toString(const T& value)
        {
            using ValueType = std::decay_t<T>;

            if constexpr (std::is_same_v<ValueType, std::string>)
            {
                return value;
            }
            else if constexpr (std::is_same_v<ValueType, std::string_view>)
            {
                return std::string(value);
            }
            else if constexpr (
                std::is_same_v<ValueType, const char*> ||
                std::is_same_v<ValueType, char*>)
            {
                return value ? value : "";
            }
            else if constexpr (std::is_same_v<ValueType, bool>)
            {
                return value ? "true" : "false";
            }
            else if constexpr (std::is_arithmetic_v<ValueType>)
            {
                if constexpr (std::is_floating_point_v<ValueType>)
                {
                    std::ostringstream stream;

                    stream.precision(
                        std::numeric_limits<ValueType>::max_digits10);

                    stream << value;

                    return stream.str();
                }
                else
                {
                    return std::to_string(value);
                }
            }
            else
            {
                static_assert(
                    std::is_same_v<ValueType, void>,
                    "Unsupported XML value type");
            }
        }
    };


    // ======================================================
    // XML Document
    // ======================================================

    class NicerXmlDocument
    {
    public:

        // Use this ctor for creating a new XmlDocument
        NicerXmlDocument() = default;

        // Use this ctor for loading/opening an existing XML file
        explicit NicerXmlDocument(const char* filename)
        {
            load(filename);
        }

        // --------------------------------------------------
        // Loading
        // --------------------------------------------------

        void load(const char* filename)
        {
            const auto result = xmlDocument.LoadFile(filename);

            if (result != tinyxml2::XML_SUCCESS)
            {
                throw std::runtime_error(
                    std::string("Failed to load XML: ") +
                    xmlDocument.ErrorStr());
            }
        }

        // --------------------------------------------------
        // Root element
        // --------------------------------------------------

        NicerXmlElement root()
        {
            return NicerXmlElement(xmlDocument.RootElement());
        }

        NicerXmlElement CreateRoot(const char* name)
        {
            if (xmlDocument.RootElement())
                throw std::runtime_error(
                    "XML document already has a root element");

            auto* element = xmlDocument.NewElement(name);

            if (!element)
                throw std::runtime_error(
                    std::string("Failed to create XML root: ") + name);

            xmlDocument.InsertEndChild(element);

            return NicerXmlElement(element);
        }

        // --------------------------------------------------
        // Saving
        // --------------------------------------------------

        void SaveToFile(const char* filename)
        {
            const auto result = xmlDocument.SaveFile(filename);

            if (result != tinyxml2::XML_SUCCESS)
            {
                throw std::runtime_error(
                    std::string("Failed to save XML: ") +
                    xmlDocument.ErrorStr());
            }
        }

        std::string SaveToText() const
        {
            tinyxml2::XMLPrinter printer;

            xmlDocument.Print(&printer);

            return printer.CStr();
        }

    private:

        tinyxml2::XMLDocument xmlDocument;
    };
}

#endif //CPPGAMELIB_NICEXML_H