#include "gtest/gtest.h"
#include "URL.h"

TEST(URLTest, URLDefaultConstruct)
{
    ThorsAnvil::Nisse::HTTP::URL     url;
    EXPECT_EQ("", url.href());
    EXPECT_EQ("", url.protocol());
    EXPECT_EQ("", url.origin());
    EXPECT_EQ("", url.host());
    EXPECT_EQ("", url.hostname());
    EXPECT_EQ("", url.port());
    EXPECT_EQ("", url.pathname());
    EXPECT_EQ("", url.query());
    EXPECT_EQ("", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/", out.str());
}

TEST(URLTest, URLShortURL)
{
    ThorsAnvil::Nisse::HTTP::URL     url("http", "localhost", "/page1");
    EXPECT_EQ("http://localhost/page1", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://localhost", url.origin());
    EXPECT_EQ("localhost", url.host());
    EXPECT_EQ("localhost", url.hostname());
    EXPECT_EQ("", url.port());
    EXPECT_EQ("/page1", url.pathname());
    EXPECT_EQ("", url.query());
    EXPECT_EQ("", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/page1", out.str());
}

TEST(URLTest, URLShortURLWithCopy)
{
    ThorsAnvil::Nisse::HTTP::URL    original("http", "localhost", "/page1");
    ThorsAnvil::Nisse::HTTP::URL    url(original);
    EXPECT_EQ("http://localhost/page1", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://localhost", url.origin());
    EXPECT_EQ("localhost", url.host());
    EXPECT_EQ("localhost", url.hostname());
    EXPECT_EQ("", url.port());
    EXPECT_EQ("/page1", url.pathname());
    EXPECT_EQ("", url.query());
    EXPECT_EQ("", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/page1", out.str());
}

/*
 * Short string optimization is messing up the URL.
 * when you do a move. The code assumed that the string
 * would dynamically allocate storage so that a move would
 * result in the transfer of that memory thus keeping all views intact.
 * But the short string optimization makes the move do an effective copy
 * thus any internal views are no longer valid.
 */
TEST(URLTest, URLShortURLWithMove)
{
    ThorsAnvil::Nisse::HTTP::URL    original("http", "localhost", "/page1");
    ThorsAnvil::Nisse::HTTP::URL    url(std::move(original));
    EXPECT_EQ("http://localhost/page1", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://localhost", url.origin());
    EXPECT_EQ("localhost", url.host());
    EXPECT_EQ("localhost", url.hostname());
    EXPECT_EQ("", url.port());
    EXPECT_EQ("/page1", url.pathname());
    EXPECT_EQ("", url.query());
    EXPECT_EQ("", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/page1", out.str());
}

TEST(URLTest, URLConstructParts)
{
    ThorsAnvil::Nisse::HTTP::URL     url("http", "thorsanvil.dev:8080", "/Plop/path/twin.stuff?ace=4#1234");
    EXPECT_EQ("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("/Plop/path/twin.stuff", url.pathname());
    EXPECT_EQ("?ace=4", url.query());
    EXPECT_EQ("#1234", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/Plop/path/twin.stuff?ace=4", out.str());
}

TEST(URLTest, URLConstructDirect)
{
    ThorsAnvil::Nisse::HTTP::URL     url("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234");
    EXPECT_EQ("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("/Plop/path/twin.stuff", url.pathname());
    EXPECT_EQ("?ace=4", url.query());
    EXPECT_EQ("#1234", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/Plop/path/twin.stuff?ace=4", out.str());
}

TEST(URLTest, URLConstructCopy)
{
    ThorsAnvil::Nisse::HTTP::URL     orig("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234");
    ThorsAnvil::Nisse::HTTP::URL     url(orig);
    EXPECT_EQ("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234", orig.href());
    EXPECT_EQ("http", orig.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", orig.origin());
    EXPECT_EQ("thorsanvil.dev:8080", orig.host());
    EXPECT_EQ("thorsanvil.dev", orig.hostname());
    EXPECT_EQ(":8080", orig.port());
    EXPECT_EQ("/Plop/path/twin.stuff", orig.pathname());
    EXPECT_EQ("?ace=4", orig.query());
    EXPECT_EQ("#1234", orig.hash());
    EXPECT_EQ("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("/Plop/path/twin.stuff", url.pathname());
    EXPECT_EQ("?ace=4", url.query());
    EXPECT_EQ("#1234", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/Plop/path/twin.stuff?ace=4", out.str());
}

TEST(URLTest, URLConstructMove)
{
    ThorsAnvil::Nisse::HTTP::URL     orig("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234");
    ThorsAnvil::Nisse::HTTP::URL     url(std::move(orig));
    EXPECT_EQ("", orig.href());
    EXPECT_EQ("", orig.protocol());
    EXPECT_EQ("", orig.origin());
    EXPECT_EQ("", orig.host());
    EXPECT_EQ("", orig.hostname());
    EXPECT_EQ("", orig.port());
    EXPECT_EQ("", orig.pathname());
    EXPECT_EQ("", orig.query());
    EXPECT_EQ("", orig.hash());
    EXPECT_EQ("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ("/Plop/path/twin.stuff", url.pathname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("/Plop/path/twin.stuff", url.pathname());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/Plop/path/twin.stuff?ace=4", out.str());
}

TEST(URLTest, URLConstructCopyAssign)
{
    ThorsAnvil::Nisse::HTTP::URL     orig("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234");
    ThorsAnvil::Nisse::HTTP::URL     url("http://Bad.com");

    url = orig;
    EXPECT_EQ("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234", orig.href());
    EXPECT_EQ("http", orig.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", orig.origin());
    EXPECT_EQ("thorsanvil.dev:8080", orig.host());
    EXPECT_EQ("thorsanvil.dev", orig.hostname());
    EXPECT_EQ(":8080", orig.port());
    EXPECT_EQ("/Plop/path/twin.stuff", orig.pathname());
    EXPECT_EQ("?ace=4", orig.query());
    EXPECT_EQ("#1234", orig.hash());
    EXPECT_EQ("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("/Plop/path/twin.stuff", url.pathname());
    EXPECT_EQ("?ace=4", url.query());
    EXPECT_EQ("#1234", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/Plop/path/twin.stuff?ace=4", out.str());
}

TEST(URLTest, URLConstructMoveAssign)
{
    ThorsAnvil::Nisse::HTTP::URL     orig("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234");
    ThorsAnvil::Nisse::HTTP::URL     url("http://Bad.com");

    url = std::move(orig);
    EXPECT_EQ("", orig.href());
    EXPECT_EQ("", orig.protocol());
    EXPECT_EQ("", orig.origin());
    EXPECT_EQ("", orig.host());
    EXPECT_EQ("", orig.hostname());
    EXPECT_EQ("", orig.port());
    EXPECT_EQ("", orig.pathname());
    EXPECT_EQ("", orig.query());
    EXPECT_EQ("", orig.hash());
    EXPECT_EQ("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4#1234", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("/Plop/path/twin.stuff", url.pathname());
    EXPECT_EQ("?ace=4", url.query());
    EXPECT_EQ("#1234", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/Plop/path/twin.stuff?ace=4", out.str());
}

TEST(URLTest, NoPath)
{
    ThorsAnvil::Nisse::HTTP::URL     url("http://thorsanvil.dev:8080?ace=4&mace=12#1234");

    EXPECT_EQ("http://thorsanvil.dev:8080?ace=4&mace=12#1234", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("", url.pathname());
    EXPECT_EQ("?ace=4&mace=12", url.query());
    EXPECT_EQ("#1234", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("?ace=4&mace=12", out.str());
}

TEST(URLTest, NoPathBadQuery)
{
    ThorsAnvil::Nisse::HTTP::URL     url("http://thorsanvil.dev:8080&ace=4&mace=12#1234");

    EXPECT_EQ("http://thorsanvil.dev:8080&ace=4&mace=12#1234", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("", url.pathname());
    EXPECT_EQ("&ace=4&mace=12", url.query());
    EXPECT_EQ("#1234", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("&ace=4&mace=12", out.str());
}

TEST(URLTest, NoPathNoQuery)
{
    ThorsAnvil::Nisse::HTTP::URL     url("http://thorsanvil.dev:8080#1234");

    EXPECT_EQ("http://thorsanvil.dev:8080#1234", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("", url.pathname());
    EXPECT_EQ("", url.query());
    EXPECT_EQ("#1234", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/", out.str());
}

TEST(URLTest, NoPathNoQueryNoHash)
{
    ThorsAnvil::Nisse::HTTP::URL     url("http://thorsanvil.dev:8080");
    EXPECT_EQ("http://thorsanvil.dev:8080", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("", url.pathname());
    EXPECT_EQ("", url.query());
    EXPECT_EQ("", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/", out.str());
}

TEST(URLTest, BadQuery)
{
    ThorsAnvil::Nisse::HTTP::URL     url("http://thorsanvil.dev:8080/Plop/path/twin.stuff&ace=4&mace=12#1234");
    EXPECT_EQ("http://thorsanvil.dev:8080/Plop/path/twin.stuff&ace=4&mace=12#1234", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("/Plop/path/twin.stuff", url.pathname());
    EXPECT_EQ("&ace=4&mace=12", url.query());
    EXPECT_EQ("#1234", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/Plop/path/twin.stuff&ace=4&mace=12", out.str());
}

TEST(URLTest, NoQuery)
{
    ThorsAnvil::Nisse::HTTP::URL     url("http://thorsanvil.dev:8080/Plop/path/twin.stuff#1234");
    EXPECT_EQ("http://thorsanvil.dev:8080/Plop/path/twin.stuff#1234", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("/Plop/path/twin.stuff", url.pathname());
    EXPECT_EQ("", url.query());
    EXPECT_EQ("#1234", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/Plop/path/twin.stuff", out.str());
}

TEST(URLTest, NoQueryNoHash)
{
    ThorsAnvil::Nisse::HTTP::URL     url("http://thorsanvil.dev:8080/Plop/path/twin.stuff");
    EXPECT_EQ("http://thorsanvil.dev:8080/Plop/path/twin.stuff", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("/Plop/path/twin.stuff", url.pathname());
    EXPECT_EQ("", url.query());
    EXPECT_EQ("", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/Plop/path/twin.stuff", out.str());
}

TEST(URLTest, NoHash)
{
    ThorsAnvil::Nisse::HTTP::URL     url("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4");
    EXPECT_EQ("http://thorsanvil.dev:8080/Plop/path/twin.stuff?ace=4", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev:8080", url.origin());
    EXPECT_EQ("thorsanvil.dev:8080", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ(":8080", url.port());
    EXPECT_EQ("/Plop/path/twin.stuff", url.pathname());
    EXPECT_EQ("?ace=4", url.query());
    EXPECT_EQ("", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/Plop/path/twin.stuff?ace=4", out.str());
}

TEST(URLTest, NoPort)
{
    ThorsAnvil::Nisse::HTTP::URL     url("http://thorsanvil.dev/Plop/path/twin.stuff?ace=4#1234");
    EXPECT_EQ("http://thorsanvil.dev/Plop/path/twin.stuff?ace=4#1234", url.href());
    EXPECT_EQ("http", url.protocol());
    EXPECT_EQ("http://thorsanvil.dev", url.origin());
    EXPECT_EQ("thorsanvil.dev", url.host());
    EXPECT_EQ("thorsanvil.dev", url.hostname());
    EXPECT_EQ("", url.port());
    EXPECT_EQ("/Plop/path/twin.stuff", url.pathname());
    EXPECT_EQ("?ace=4", url.query());
    EXPECT_EQ("#1234", url.hash());

    std::stringstream out;
    out << url;
    EXPECT_EQ("/Plop/path/twin.stuff?ace=4", out.str());
}






