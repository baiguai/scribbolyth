#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <ftxui/component/app.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/task.hpp>
#include <ftxui/dom/elements.hpp>

#include <atomic>
#include <chrono>
#include <thread>

#ifndef _WIN32
#include <termios.h>
#include <unistd.h>
#endif

#include "editor/editor_state.hpp"
#include "editor/editor.hpp"
#include "treeview/treeview.hpp"
#include "config/config.hpp"
#include "bookmarks/bookmarks.hpp"
#include "browser/browser.hpp"
#include "calc/calc.hpp"
#include "help/help.hpp"
#include "regex/regex.hpp"
#include "history/history.hpp"
#include "recent/recent.hpp"
#include "links/links.hpp"
#include "links/brokelinks.hpp"
#include "linktree/linktree.hpp"
#include "op/op.hpp"
#include "search/search.hpp"
#include "undo/undo.hpp"

using namespace ftxui;

//// Custom Help Topics ////////////////////////////////////////////////////////
    /*[/Introduction]
    Introduction
    Developer documentation for Scribbolyth.

    See: _Using This Help System_
    */

    /*[/Introduction/Using This Help System]
        This help system is built in the .html version of Scribbolyth (called Scribboleth).

        Use: ?
            For the key bindings help.

        Saving this File:
            You will want to use 'S' in TREE mode, and save it with the file name: devnotes
            Then replace the original file with the downloaded copy.

        Notes:
            It has most of the features that Scribbolyth has.
            If you change the theme of this file, and add bookmarks in it - and save that, replacing this file
            if you re-generate it, those are preserved.
    */

    /*[/Introduction/Key Codes]
    Key Codes

    Key codes are defined within the ./config/commands.conf file.

    (see _Key Binding Translation_)
    */

    /*[/How To Guides/Edit a Specific Method]
        If you need to work on a specific method, you can use this help system
        to do so...

        * If you have an idea what the method does, search for related words here.
        * Or search for part of its name, this help system will show the file name.
        * You can use the search features of the help system, like REGEX search etc.
        * In the code file, search for the node title in the help system - or the actual method name as called out here.

        For example, if you need to modify the treeview's expand all feature, search for
        expand all. You will see the treeview.cpp has a method called: ExpandAll - search for that in treeview.cpp.
    */

    /*[/How To Guides/Add a Key Binding]
        To add a key binding:

        * Add the key binding definition to the commands.conf file.
        * You can see how other bindings have been implemented by searching the
          source code for the Op value. That is the starting point in the code.
        * Also note the MODE for the existing binding. If it is TREE, start
          searching in the treeview.cpp file. If it is NORMAL, VISUAL, etc you
          could start looking in the editor.cpp file. There are some exceptions
          where methods are in other supporting code files, so you can check
          those. A good recursive file contents search tool is helpful!

    */

    /*[/General Notes/Noteworthy Features/Scroll Past]
        Scroll past is an interesting feature.
        See:

        _Scroll Past Helper Class_
        _Render the Editor_

        It will calculate the height of the view port and insert enough blank
        spaces to allow for scrolling so that the cursor remains in the middle
        of the screen. Without this the scrolling would stop as soon as the last
        line of text is scrolled into view.
    */

    /*[/General Notes/Noteworthy Features/Documentation Generation]
        This help system was created using the 'documentation from comments'
        tool packaged with Scribbolyth.

        This tool is located here:
        ./docsgen/

        To regenerate it run:
        ./docsgen/gendocs.sh

        There currently isn't a Windows .bat script - one will be provided in
        the future. It uses the following:
        ./config/scribboleth.html

        As a template. So when there are updates to Scribboleth (the stand alone
        .html version of Scribbolyth, you will want to replace this file with
        the updated version.

        There is also a help file that describes how to format your comments to
        be used by the gendocs script located here:
        ./docsgen/help.html
    */

    /*[/General Notes/Configuration/commands.conf]
        The ./config/commands.conf file defines the key bindings that are available
        in Scribbolyth. Any existing Op can have a customized key binding that
        will call it - simply by defining it within this configuration file.

        However, detailed information on each key binding can also be defined.
        So that when the user selects a particular key binding - you can provide
        them with much more comprehensive information on it.

        See _Command Details_
    */

    /*[/General Notes/Configuration/Command Details]
        Detailed information about your defined key bindings can be created within
        the ./config/commands_detail/ directory. These are identified by:
        * MODE
        * Underscore '_'
        * Key Binding

        For example - a TREE mode 'j' key binding detail would be stored in:
        ./config/commands_detail/tree_j.txt

        Since these details need to reference the key binding you have defined, they
        aren't Op specific. So if you change a key binding - you will want to rename
        and change the contents of any corresponding details file you might have for
        it.

        Since details are tied to their bindings using file names, some characters
        need to be translated so that we can have a valid file name.

        See: _Key Binding Translation_

        You can refer to the details that ship with Scribbolyth as examples of
        how to do this.


        Note:
        You don't have to define any detailed information, and it simply won't
        show when you user hits Enter.
    */

    /*[/General Notes/Configuration/Command Details/Key Binding Translation]
+--------------------+----------------------------------------+
| Key                | File name piece                        |
+--------------------+----------------------------------------+
| A-Z                | shift-a ... shift-z (so J → shift-j)   |
| a-z, 0-9           | as-is                                  |
| space (joins keys) | - ("g g" → g-g, "d i w" → d-i-w)       |
| :                  | colon                                  |
| /                  | slash                                  |
| \                  | backslash                              |
| <                  | lt                                     |
| >                  | gt                                     |
| *                  | star                                   |
| ?                  | question                               |
| "                  | quote                                  |
| |                  | pipe                                   |
| anything else      | literally (#, $, `, [, ], ;, !, ...)   |
+--------------------+----------------------------------------+

GLOBAL rows — named by command, using the per-character rules: :open→global_open.txt,
:o!→global_o!.txt, :O!→global_shift-o!.txt, :U→global_shift-u.txt.
Entries sharing an op inherit via the same-op fallback (e.g. :o uses global_open.txt).

Examples
- TREE ArrowUp → tree_arrowup.txt
- TREE "g g" → tree_g-g.txt
- TREE J → tree_shift-j.txt
- TREE / → tree_slash.txt
- NORMAL D → normal_shift-d.txt
- NORMAL Ctrl; → normal_ctrl;.txt
- GLOBAL :open → global_open.txt
    */

    /*[/General Notes/Compiling/config.sh]
        The CMakeLists.txt is compiled using the ./config.sh in conjunction with
        the ./CMakeLists.txt.in file.

        This allows you to list your project's files in one single location
        and they are utilized in both the Make file and the various build
        scripts.


        The current structure of the config.sh is:



        #!/bin/bash
        
        # Central configuration - edit values here, all scripts pick them up
        
        APP_NAME="scribbolyth"
        
        SOURCES=(
            "src/main.cpp"
            ...
        )
        
        LIBS=(
            "ftxui::screen"
            "ftxui::dom"
            "ftxui::component"
            ...
        )
    */

    /*[/General Notes/Compiling/CMakeLists.txt.in]
        This file is the template that is copied and populated via the
        _config.sh_. A new CMakeLists.txt is created and loaded with the
        populated version of the content of the CMakeLists.txt.in.
    */

    /*[/General Notes/Compiling/Updating an Existing Instance]
      If you already have Scribbolyth 'installed' and you've just done a
      rebuild...
      You will want to copy everything in the output directory EXCEPT the:
      init.conf

      to the directory where you have the scribbolyth executable.
    */
////////////////////////////////////////////////////////////////////////////////

//!_structure=/Project Structure=../
//!_coderoot=/Source Code

/*[./Introduction to Main.cpp]
    Main.cpp, of course, contains the main(...) entry point method.
    However it also defines the state variable as well as building the primary
    TUI interface.
    It handles configuration path specifications as well as global level
    key binding operators.

    It handles TUI focus - between Editor and Treeview.

    And it also handles the Command input field.

    This is also where you will set the application version value.


    It also calls the Ftxui screen loop.
*/


/*!
    Main
    Scribbolyth's application entry point.

    !_method
*/
int main(int, char** argv) {
    /*!
        Variables
        Constructs the persistent editor state as well as the editor and treeview elements.

        ----
    */
    //>>
    auto version = "1.2.0";

    auto state = std::make_shared<EditorState>();

    auto editor_comp = scribbolyth::editor::MakeEditor(state);
    auto treeview_comp = scribbolyth::treeview::MakeTreeView(state);

    state->focus_editor = [editor_comp] { editor_comp->TakeFocus(); };
    state->focus_treeview = [treeview_comp] { treeview_comp->TakeFocus(); };

    auto treeview_wrap = treeview_comp;
    auto editor_wrap = editor_comp;

    auto main_split = ResizableSplitLeft(treeview_wrap, editor_wrap, &state->treeview_width);

    // 'N' in TREE mode hides the tree pane; render the editor on its own in
    // that case instead of the split, so the editor gets the full width.
    auto main_view = Renderer(main_split, [state, main_split, editor_wrap]
    {
        if (state->treeview_visible)
        {
            return main_split->Render();
        }
        return editor_wrap->Render();
    });

    auto screen = App::Fullscreen();
    auto quit = screen.ExitLoopClosure();
    //<<
    /*|
        ----
    */
    /*!*/

#ifndef _WIN32
    /*!
        WIN32
        For Windows, a termios struct is used.

    */
    //>>
    struct termios term;
    if (tcgetattr(STDIN_FILENO, &term) == 0)
    {
        term.c_lflag &= ~ISIG;
        tcsetattr(STDIN_FILENO, TCSANOW, &term);
    }
    //<<
    /*!*/
#endif

    /*!
        Operations
        All of the key binding operations are declared here.
        You can look in the commands.conf and search for the OP in this code.

        Examples:
    */
    //>>
    state->operations["quit"] = [state, quit](const std::string&, int)
    {
        if (state->changed)
        {
            state->status = "Unsaved changes - use :w to save or :qa! to quit without saving";
            return;
        }
        quit();
    };
    state->operations["quit_force"] = [quit](const std::string&, int) { quit(); };
    state->commands["qa"] = "quit";
    state->commands["qa!"] = "quit_force";
    //<<

    state->operations["calc"] = [state](const std::string& args, int)
    {
        std::string result;
        if (!scribbolyth::calc::Evaluate(args, result))
        {
            state->status = "Calc error: " + result;
            return;
        }
        state->command_buffer = ":" + result;
        state->command_cursor = static_cast<int>(state->command_buffer.size());
        state->command_keep_open = true;
    };

    //>>
    state->operations["show_version"] = [state, &version](const std::string&, int)
    {
        state->command_buffer = ":" + std::string(version);
        state->command_cursor = static_cast<int>(state->command_buffer.size());
        state->command_keep_open = true;
    };
    state->commands["version"] = "show_version";
    //<<

    //>>
    bool show_help = false;
    state->operations["show_help"] = [&show_help](const std::string&, int) { show_help = true; };
    //<<

    bool show_regex = false;
    state->operations["show_regex"] = [&show_regex](const std::string&, int) { show_regex = true; };

    bool show_search = false;
    state->operations["search_start"] = [&show_search](const std::string&, int) { show_search = true; };

    bool show_search_results = false;
    state->operations["search_results_start"] =
        [&show_search_results](const std::string&, int) { show_search_results = true; };

    bool show_link_picker = false;
    state->operations["insert_link"] = [&show_link_picker](const std::string&, int) { show_link_picker = true; };

    bool show_bookmarks = false;
    state->operations["bookmarks"] = [&show_bookmarks](const std::string&, int) { show_bookmarks = true; };
    state->commands["bookmarks"] = "bookmarks";

    //>>
    bool show_links = false;
    state->operations["links"] = [&show_links](const std::string&, int) { show_links = true; };
    state->commands["links"] = "links";
    //<<

    bool show_dead_links = false;
    state->operations["show_broke_links"] = [&show_dead_links](const std::string&, int) { show_dead_links = true; };
    state->commands["show_broke_links"] = "show_broke_links";

    bool show_link_tree = false;
    state->operations["show_link_tree"] = [&show_link_tree](const std::string&, int) { show_link_tree = true; };
    state->commands["linktree"] = "show_link_tree";

    bool show_history = false;
    state->operations["history"] = [&show_history](const std::string&, int) { show_history = true; };

    bool show_recent = false;
    auto recent_force = std::make_shared<bool>(false);
    const auto open_recent = [&show_recent, &state, &recent_force](bool force)
    {
        const std::size_t removed = scribbolyth::recent::PruneRecentFiles(state->recent_files);
        if (removed > 0)
        {
            if (!state->init_path.empty())
            {
                scribbolyth::config::WriteRecentFiles(state->init_path, state->recent_files);
            }
            state->status = "Removed " + std::to_string(removed) +
                " stale recent entr" + (removed == 1 ?"y" : "ies");
        }
        *recent_force = force;
        show_recent = true;
    };
    state->operations["recents"] = [&open_recent](const std::string&, int) { open_recent(false); };
    state->operations["recents_force"] = [&open_recent](const std::string&, int) { open_recent(true); };

    state->operations["open_prev"] = [state](const std::string&, int)
    {
        const std::size_t removed = scribbolyth::recent::PruneRecentFiles(state->recent_files);
        if (removed > 0 && !state->init_path.empty())
        {
            scribbolyth::config::WriteRecentFiles(state->init_path, state->recent_files);
        }
        if (state->recent_files.size() < 2)
        {
            state->status = "No previous file in recents";
            return;
        }
        auto it = state->operations.find("open");
        if (it != state->operations.end())
        {
            const std::string target = state->recent_files[1];
            it->second(target, 1);
        }
    };

    bool show_undo = false;
    state->operations["undo"] = [&show_undo](const std::string&, int) { show_undo = true; };

    bool show_file_browser = false;
    state->show_file_browser = &show_file_browser;
    /*!*/

    /*!
        Config Paths
        Set the commands, regex, html template, and init config paths.
    */
    //>>
    namespace fs = std::filesystem;
    fs::path config_path = fs::path(argv[0]).parent_path() / "commands.conf";
    if (!fs::exists(config_path))
    {
        config_path = "commands.conf";
    }

    fs::path regex_path = fs::path(argv[0]).parent_path() / "regex.conf";
    if (!fs::exists(regex_path))
    {
        regex_path = "regex.conf";
    }
    //<<
    if (!scribbolyth::config::LoadConfig(config_path.string(), state))
    {
        std::cerr << "Warning: could not load config from " << config_path.string() << "\n";
        std::cerr << "Only the built-in ':qa' command is available.\n";
    }

    //>>
    fs::path template_path = fs::path(argv[0]).parent_path() / "scribboleth.html";
    if (!fs::exists(template_path))
    {
        template_path = "scribboleth.html";
    }
    state->template_path = template_path.string();
    //<<

    //>>
    fs::path init_path;
    if (const char* env = std::getenv("SCRIBBOLYTH_INIT"); env != nullptr && *env != '\0')
    {
        init_path = env;
    }
    else
    {
        init_path = fs::path(argv[0]).parent_path() / "init.conf";
    }
    state->init_path = init_path.string();
    //<<
    /*!*/

    /*!
        Recent Files
        Recent file handling is done here - including cleaning out dead links.
    */
    std::string last_file;
    if (scribbolyth::config::ReadInit(init_path.string(), last_file, state->recent_files,
                                      state->bookmarked_dirs,
                                      state->status_timeout) && !last_file.empty())
    {
        auto it = state->operations.find("open");
        std::error_code ec;
        if (it != state->operations.end() && fs::exists(last_file, ec))
        {
            it->second(last_file, 1);
        }
    }

    if (std::size_t removed = scribbolyth::recent::PruneRecentFiles(state->recent_files))
    {
        std::cerr << "Removed " << removed << " stale recent entr"
                  << (removed == 1 ? "y" : "ies") << " from init.conf\n";
        scribbolyth::config::WriteInit(init_path.string(), last_file, state->recent_files,
                                       state->bookmarked_dirs, state->status_timeout);
    }
    /*!*/

    /*!
        Command
        The command input is caught here, including Escape and Return.
    */
    InputOption command_option;
    command_option.transform = [](InputState state)
    {
        state.element |= bgcolor(Color::Black) | color(Color::White);
        if (state.is_placeholder)
                state.element |= dim;
        return state.element;
    };
    command_option.cursor_position = &state->command_cursor;
    auto command_input = Input(&state->command_buffer, ":", command_option);

    auto command_wrapper = Renderer(command_input, [state, command_input] {
        if (state->mode != Mode::COMMAND)
            return emptyElement() | size(WIDTH, EQUAL, 0);
        return command_input->Render();
    });

    auto command_handler = CatchEvent(command_wrapper, [state](Event event) {
        // A path prompt (e.g. :open) may arrive prefilled with the last-used
        // directory, shown as `:open /last/dir/`.  Typing '\' strips just
        // that auto-inserted prefix so the user can type a path from scratch;
        // we remember the prefix in command_path_prefix and drop only that
        // exact text.  Once stripped the prefix is cleared, so any following
        // '\' is a normal character (important for Windows paths).
        if (event.is_character() && event.character() == "\\"
            && !state->command_path_prefix.empty())
        {
            const std::string& prefix = state->command_path_prefix;
            const std::size_t pos = state->command_buffer.find(prefix);
            if (pos != std::string::npos)
            {
                state->command_buffer.erase(pos, prefix.size());
                state->command_cursor = static_cast<int>(state->command_buffer.size());
            }
            state->command_path_prefix.clear();
            return true;
        }
        if (event == Event::Tab)
        {
            scribbolyth::op::CompleteCommand(state);
            return true;
        }
        if (event == Event::Escape || event == Event::Return) {
            if (event == Event::Return)
            {
                const std::string& buffer = state->command_buffer;
                if (!buffer.empty() && buffer[0] == '/')
                    scribbolyth::op::ExecuteSearch(state, buffer);
                else
                    scribbolyth::op::ExecuteCommand(state, buffer);
                if (state->command_keep_open)
                {
                    // The command made the field show something (e.g. :calc's
                    // result): keep the command line open on that content.
                    state->command_keep_open = false;
                    return true;
                }
            }
            state->command_buffer.clear();
            state->command_cursor = 0;
            state->command_path_prefix.clear();
            if (state->active_child)
                *state->active_child = 0;
            state->mode = state->mode_before_command;
            if (state->mode == Mode::TREE)
            {
                if (state->focus_treeview) state->focus_treeview();
            }
            else
            {
                if (state->focus_editor) state->focus_editor();
            }
            return true;
        }
        return false;
    });
    /*!*/


    auto status_cache = std::make_shared<std::pair<std::string, std::chrono::steady_clock::time_point>>();
    auto status_on_screen = std::make_shared<std::atomic<bool>>(false);

    /*!
        Ftxui Status Bar Renderer

        Handles the active child in the state.
        Creates the containers to build the TUI.
        Creates the various dialogs and adds them to a modals list:
        Handles the showing of modal dialogs and the Screen loop.

        Shows the current mode, the open file path (when the document is
        backed by a file) and the descendant count of the selected node.

    */
    auto status_bar = Renderer([state, status_cache, status_on_screen]
    {
        std::string mode_str = ModeName(state->mode);
        if (state->changed)
        {
            mode_str += " [+]";
        }
        ftxui::Elements parts = {
            text(mode_str) | bold,
            // separator(),
            // text(" scribbolyth ") | dim,
        };
        /*|

        * Path of the open file, kept on the state by the treeview. Hidden
        when the document is new or was imported from HTML (empty path).

        */
        if (!state->current_file.empty())
        {
            parts.push_back(separator());
            parts.push_back(text(" " + state->current_file + " ") | dim);
        }
        /*|

        * Descendant count of the selected node, or of the whole document when
        nothing is selected (right after a load/import). Hidden on an empty
        document so a blank start shows only the mode.

        */
        if (state->active_node != nullptr || state->active_descendants > 0)
        {
            const int n = state->active_descendants;
            parts.push_back(separator());
            parts.push_back(text(" " + std::to_string(n)
                                 + (n == 1 ? " descendant " : " descendants ")) | dim);
        }

        /*|

        * Handles the disappearing status bar messages.

        */
        const auto now = std::chrono::steady_clock::now();
        if (state->status != status_cache->first)
        {
            *status_cache = {state->status, now};
        }
        else if (!state->status.empty() && state->status_timeout > 0 &&
                 now - status_cache->second >= std::chrono::seconds(state->status_timeout))
        {
            state->status.clear();
            status_cache->first.clear();
        }
        status_on_screen->store(!state->status.empty());
        if (!state->status.empty())
        {
            parts.push_back(separator());
            parts.push_back(text(" " + state->status + " ") | dim);
        }
        return hbox(std::move(parts)) | bgcolor(Color::Blue);
    });

    int active_child = 0;
    state->active_child = &active_child;

    //>>
    auto container = Container::Vertical({
        main_view | flex,
        command_handler,
        status_bar,
    }, &active_child);
    //<<

    /*|

    */
    //>>
    auto help_comp = scribbolyth::help::MakeHelpDialog(state, config_path.string(), &show_help);
    auto regex_comp = scribbolyth::regex::MakeRegexDialog(state, regex_path.string(), &show_regex);
    auto search_comp = scribbolyth::search::MakeSearchDialog(state, &show_search);
    auto link_picker_comp = scribbolyth::search::MakeSearchDialog(state, &show_link_picker, scribbolyth::search::DialogMode::InsertLink);
    auto search_results_comp = scribbolyth::search::MakeSearchDialog(state, &show_search_results, scribbolyth::search::DialogMode::CreateResults);
    auto bookmarks_comp = scribbolyth::bookmarks::MakeBookmarksDialog(state, &show_bookmarks);
    auto links_comp = scribbolyth::links::MakeLinksDialog(state, &show_links);
    auto dead_links_comp = scribbolyth::brokenlinks::MakeDeadLinksDialog(state, &show_dead_links);
    auto link_tree_comp = scribbolyth::linktree::MakeLinkTreeDialog(state, &show_link_tree);
    auto history_comp = scribbolyth::history::MakeHistoryDialog(state, &show_history);
    auto recent_comp = scribbolyth::recent::MakeRecentDialog(state, &show_recent, recent_force);
    auto undo_comp = scribbolyth::undo::MakeUndoDialog(state, &show_undo);
    auto browser_comp = scribbolyth::browser::MakeFileBrowserDialog(state, &show_file_browser);
    auto modals = {
        std::tuple(help_comp,        &show_help),
        std::tuple(regex_comp,       &show_regex),
        std::tuple(search_comp,      &show_search),
        std::tuple(search_results_comp, &show_search_results),
        std::tuple(link_picker_comp, &show_link_picker),
        std::tuple(bookmarks_comp,   &show_bookmarks),
        std::tuple(links_comp,       &show_links),
        std::tuple(dead_links_comp,  &show_dead_links),
        std::tuple(link_tree_comp,   &show_link_tree),
        std::tuple(history_comp,     &show_history),
        std::tuple(recent_comp,      &show_recent),
        std::tuple(undo_comp,        &show_undo),
        std::tuple(browser_comp,     &show_file_browser),
    };

    auto root = container;
    for (auto& [comp, show] : modals)
    {
        root = Modal(root, comp, show);
    }
    //<<

    // FTXUI only redraws on input events, so without this ticker a timed-out
    // status message would linger until the next keypress. Posts a wakeup
    // only while a status message is on screen, so there is no idle cost.
    //
    // The wakeup asks for an animation frame instead of posting a key event:
    // a key event is delivered to the component tree like a keystroke, and
    // would abort any pending multi-key sequence (e.g. "d d", "g t").
    std::atomic<bool> running{true};
    std::thread status_watcher([&]
    {
        while (running)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            if (status_on_screen->load())
            {
                screen.Post(ftxui::Closure([&screen]() { screen.RequestAnimationFrame(); }));
            }
        }
    });

    screen.Loop(root);

    running = false;
    status_watcher.join();

    // Break the shared_ptr cycles the UI graph creates (the editor/treeview
    // components hold `state_`, while `state` holds them via focus_*/the op
    // lambdas capture `state`). Without this, EditorState and everything it
    // owns leak on return.
    state->operations.clear();
    state->focus_editor = nullptr;
    state->focus_treeview = nullptr;
    /*!*/

    /*!*/
    return 0;
}

/*[/Contact]
Contact
*/
