
#include <file/NicerXml.h>

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <chrono>

using namespace gamelib;

class NicerXmlTests : public ::testing::Test
{
protected:

    std::filesystem::path filename;

    void SetUp() override
    {
        const auto timestamp =
            std::chrono::steady_clock::now()
                .time_since_epoch()
                .count();

        filename = std::filesystem::temp_directory_path() /
            ("NicerXml_" + std::to_string(timestamp) + ".xml");
    }

    void TearDown() override
    {
        std::error_code error;
        std::filesystem::remove(filename, error);
    }

    void CreateTestXmlFile() const
    {
        std::ofstream file(filename);

        file <<
            R"(
            <configuration>
               <server name="primary" otherName="1st">
                 <host>localhost</host>)
                  <port>8080</port>
                  <enabled>true</enabled>
               </server>
              <server name="secondary" otherName="2nd">
                  <host>192.168.1.10</host>
                   <port>9090</port>
                    <enabled>false</enabled>
               </server>
            </configuration>
            )";
    }
};


// ======================================================
// Document tests
// ======================================================

TEST_F(NicerXmlTests, CreateDocument)
{
    // Prepare a new XML document for creation.
    NicerXmlDocument doc;

    // Make the root node.
    const auto root = doc.CreateRoot("configuration");

    ASSERT_TRUE(root);
    EXPECT_STREQ(root.name(), "configuration");
}

TEST_F(NicerXmlTests, CreateRootOnlyOnce)
{
    // Prepare a new XML document for creation.
    NicerXmlDocument doc;

    // Make the root node.
    doc.CreateRoot("configuration");

    EXPECT_THROW(
        doc.CreateRoot("another"),
        std::runtime_error);
}

TEST_F(NicerXmlTests, LoadDocument)
{
    CreateTestXmlFile();

    // Load up the file
    NicerXmlDocument doc(filename.string().c_str());

    // Check that it has a root element loaded
    ASSERT_TRUE(doc.root());

    // Check the root element is correct
    EXPECT_STREQ(doc.root().name(), "configuration");
}

TEST_F(NicerXmlTests, SaveDocument)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Make the root element
    // Create root element
    auto root = doc.CreateRoot("configuration");

    // Add child element to root element
    root.AddChild("name").SetValue("test"); // <name>test</name>

    // Save it back to filesystem
    EXPECT_NO_THROW(doc.SaveToFile(filename.string().c_str()));

    // Ensure that happened
    ASSERT_TRUE(std::filesystem::exists(filename));

    // Re-load it back up
    NicerXmlDocument loaded(filename.string().c_str());

    // Inspect the contents is as expected

    // Use to root elements [] operator to find the first child named "name"
    EXPECT_EQ(loaded.root()["name"].ReadValueAs<std::string>(),"test");
}


TEST_F(NicerXmlTests, SaveDocumentToString)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    root.AddChild("host").SetValue("localhost"); // <host>192.168.1.10</host>
    root.AddChild("port").SetValue(8080); // <port>9090</port>
    root.AddChild("enabled").SetValue(true); // <enabled>false</enabled>

    // Save to string
    const std::string xml = doc.SaveToText();

    // Inspect the string represents the XML we've just written
    EXPECT_FALSE(xml.empty());

    EXPECT_NE(xml.find("<configuration>"), std::string::npos);
    EXPECT_NE(xml.find("<host>localhost</host>"), std::string::npos);
    EXPECT_NE(xml.find("<port>8080</port>"), std::string::npos);
    EXPECT_NE(xml.find("<enabled>true</enabled>"), std::string::npos);
    EXPECT_NE(xml.find("</configuration>"), std::string::npos);
}

TEST_F(NicerXmlTests, SaveDocumentToStringCanBeReloaded)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element called configuration
    auto root = doc.CreateRoot("configuration");

    // Add child element to root with its value set to 8080
    root.AddChild("port").SetValue(8080);

    // Serialize it
    const std::string xml = doc.SaveToText();

    // Use TinyXML to check the serialized XML is valid/readable
    tinyxml2::XMLDocument parsed;

    ASSERT_EQ(parsed.Parse(xml.c_str()), tinyxml2::XML_SUCCESS);

    // Use TinyXML to validate the child we added to root element
    auto* port = parsed.RootElement()->FirstChildElement("port");

    ASSERT_NE(port, nullptr);

    EXPECT_STREQ(port->GetText(), "8080");
}


TEST_F(NicerXmlTests, LoadingMissingFileThrows)
{
    EXPECT_THROW(NicerXmlDocument(filename.string().c_str()), std::runtime_error);
}


// ======================================================
// Navigation tests
// ======================================================

TEST_F(NicerXmlTests, NavigateToChild)
{
    CreateTestXmlFile();

    NicerXmlDocument doc(filename.string().c_str());

    // Find the server child element in the root element
    const auto server = doc.root()["server"];

    // Found it?
    ASSERT_TRUE(server);

    // Is it set correctly
    EXPECT_STREQ(server.name(), "server");
}

TEST_F(NicerXmlTests, MissingChildReturnsEmptyElement)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    const auto root = doc.CreateRoot("configuration");

    // try find it
    auto found = root["server"];

    // should not be found
    EXPECT_FALSE(found);
}

TEST_F(NicerXmlTests, NavigateThroughMultipleLevels)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    // Chain the creation of elements
    root.AddChild("server")
        .AddChild("settings")
        .AddChild("port")
        .SetValue(8080);

    // Read via chain of elements
    auto port = root["server"]["settings"]["port"];

    ASSERT_TRUE(port);

    EXPECT_EQ(port.ReadValueAs<int>(), 8080);
}


// ======================================================
// Reading value tests
// ======================================================

TEST_F(NicerXmlTests, ReadString)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    root.AddChild("host").SetValue("localhost");

    EXPECT_EQ(root["host"].ReadValueAs<std::string>(),"localhost");
}

TEST_F(NicerXmlTests, ReadInteger)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    root.AddChild("port").SetValue(8080);

    EXPECT_EQ(root["port"].ReadValueAs<int>(), 8080);
}

TEST_F(NicerXmlTests, ReadBoolean)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    root.AddChild("enabled").SetValue(true);
    root.AddChild("disabled").SetValue(false);

    EXPECT_TRUE(root["enabled"].ReadValueAs<bool>());
    EXPECT_FALSE(root["disabled"].ReadValueAs<bool>());
}

TEST_F(NicerXmlTests, ReadFloatingPoint)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    root.AddChild("value").SetValue(3.14159);

    EXPECT_NEAR(
        root["value"].ReadValueAs<double>(),
        3.14159,
        0.000001);
}

TEST_F(NicerXmlTests, ReadDefaultValue)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    EXPECT_EQ(root["port"].ReadValueAs(8080), 8080);
}

TEST_F(NicerXmlTests, ReadDefaultAttribute)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    EXPECT_EQ(
        root.ReadAttributeAs<int>("port", 8080),
        8080);
}

TEST_F(NicerXmlTests, InvalidIntegerThrows)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    root.AddChild("port").SetValue("invalid");

    EXPECT_THROW(
        root["port"].ReadValueAs<int>(),
        std::runtime_error);
}

TEST_F(NicerXmlTests, InvalidBooleanThrows)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    root.AddChild("enabled").SetValue("yes");

    EXPECT_THROW(
        root["enabled"].ReadValueAs<bool>(),
        std::runtime_error);
}

TEST_F(NicerXmlTests, MissingElementValueThrows)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    EXPECT_THROW(
        root["missing"].ReadValueAs<int>(),
        std::runtime_error);
}


// ======================================================
// Attribute tests
// ======================================================

TEST_F(NicerXmlTests, ReadAttribute)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    root.AddChild("server").SetAttribute("name", "primary");

    EXPECT_EQ(
        root["server"].ReadAttributeAs<std::string>("name"),
        "primary");
}

TEST_F(NicerXmlTests, SetAttribute)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    auto server = root.AddChild("server");

    server.SetAttribute("port", 8080);

    EXPECT_EQ(server.ReadAttributeAs<int>("port"), 8080);
}

TEST_F(NicerXmlTests, SetBooleanAttribute)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    auto server = root.AddChild("server");

    server.SetAttribute("enabled", true);

    EXPECT_TRUE(server.ReadAttributeAs<bool>("enabled"));
}

TEST_F(NicerXmlTests, HasAttribute)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    auto server = root.AddChild("server");

    server.SetAttribute("name", "primary");

    EXPECT_TRUE(server.HasAttribute("name"));
    EXPECT_FALSE(server.HasAttribute("missing"));
}

TEST_F(NicerXmlTests, RemoveAttribute)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    auto server = root.AddChild("server");

    server.SetAttribute("name", "primary");

    server.RemoveAttribute("name");

    EXPECT_FALSE(server.HasAttribute("name"));
}

TEST_F(NicerXmlTests, MissingAttributeThrows)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    EXPECT_THROW(
        root.ReadAttributeAs<std::string>("missing"),
        std::runtime_error);
}

TEST_F(NicerXmlTests, GetAttributes)
{
    CreateTestXmlFile();

    NicerXmlDocument doc(filename.string().c_str());

    auto attributes = doc.root()["server"].GetAttributes();

    // Should contain two attributes
    EXPECT_TRUE(attributes.size() == 2);

    // called name
    EXPECT_TRUE(std::count(attributes.begin(), attributes.end(), "name") == 1);
    // and otherName
    EXPECT_TRUE(std::count(attributes.begin(), attributes.end(), "otherName") == 1);
}


// ======================================================
// Element creation tests
// ======================================================

TEST_F(NicerXmlTests, AddChild)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    auto server = root.AddChild("server");

    ASSERT_TRUE(server);

    EXPECT_STREQ(server.name(), "server");
}

TEST_F(NicerXmlTests, SetElementValue)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    root.AddChild("host").SetValue("localhost");

    EXPECT_EQ(
        root["host"].ReadValueAs<std::string>(),
        "localhost");
}

TEST_F(NicerXmlTests, ChainedElementCreation)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    root.AddChild("server")
        .AddChild("settings")
        .AddChild("port")
        .SetValue(8080);

    EXPECT_EQ(
        root["server"]["settings"]["port"].ReadValueAs<int>(),
        8080);
}


// ======================================================
// Children tests
// ======================================================

TEST_F(NicerXmlTests, GetAllChildren)
{
    CreateTestXmlFile();

    NicerXmlDocument doc(filename.string().c_str());

    auto children = doc.root().GetChildrenByName();

    EXPECT_EQ(children.size(), 2);
}

TEST_F(NicerXmlTests, GetChildrenByName)
{
    CreateTestXmlFile();

    NicerXmlDocument doc(filename.string().c_str());

    auto children = doc.root().GetChildrenByName("server");

    EXPECT_EQ(children.size(), 2);
}

TEST_F(NicerXmlTests, IterateChildren)
{
    CreateTestXmlFile();

    NicerXmlDocument doc(filename.string().c_str());

    int count = 0;

    for (const auto& child : doc.root().GetChildrenByName())
    {
        EXPECT_STREQ(child.name(), "server");
        ++count;
    }

    EXPECT_EQ(count, 2);
}


// ======================================================
// Removal tests
// ======================================================

TEST_F(NicerXmlTests, RemoveChild)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    root.AddChild("server");
    root.AddChild("database");

    root.remove("server");

    EXPECT_FALSE(root["server"]);
    EXPECT_TRUE(root["database"]);
}

TEST_F(NicerXmlTests, RemoveAllMatchingChildren)
{
    CreateTestXmlFile();

    NicerXmlDocument doc(filename.string().c_str());

    auto root = doc.root();

    root.RemoveChildren("server");

    EXPECT_TRUE(root.GetChildrenByName("server").empty());
}

TEST_F(NicerXmlTests, RemoveAllChildren)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    root.AddChild("server");
    root.AddChild("database");

    root.RemoveAllChildren();

    EXPECT_TRUE(root.GetChildrenByName().empty());
}

TEST_F(NicerXmlTests, RemoveMissingChildDoesNothing)
{
    // Prepare to create a new XML document
    NicerXmlDocument doc;

    // Create root element
    auto root = doc.CreateRoot("configuration");

    EXPECT_NO_THROW(root.remove("missing"));

    EXPECT_TRUE(root.GetChildrenByName().empty());
}
