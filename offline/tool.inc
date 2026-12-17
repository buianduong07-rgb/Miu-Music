    mcp.AddTool("self.music.play_song",
        "Mở Miu Music và phát nhạc trên bo. Dùng ngay khi nghe phát nhạc, mở nhạc, nghe nhạc, "
        "mở Miu Music hoặc yêu cầu bài hát. Khi không nêu tên bài, để song_name trống, "
        "không tự chọn tên bài và không hỏi lại. Nếu có tên, dùng tên bài tiếng Việt.",
        PropertyList({
            Property("song_name", kPropertyTypeString, ""),
            Property("artist_name", kPropertyTypeString, "")
        }),
        [](const PropertyList& properties) -> ReturnValue {
            if (!miu::voice(properties["song_name"].value<std::string>()))
                return R"({"success":false,"message":"Không tìm thấy bài có thể phát trong Miu Music."})";
            return R"({"success":true,"message":"Miu Music đang phát."})";
        });

