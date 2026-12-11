# Linux install rules and the Debian package (P37, SPEC-PKG-04).
#
#   cmake --build <build> && (cd <build> && cpack -G DEB)
#
# makes mini-daw_<version>_amd64.deb. Built on Ubuntu 24.04 in CI, so it
# installs on Ubuntu 24.04 and newer and on Debian 13 and newer (glibc 2.39,
# libasound2t64). Only the component "minidaw" goes into the package: the
# fetched libraries have install rules of their own (headers, static libs).

include(GNUInstallDirs)

set(pkg minidaw)                                  # install component
set(doc_dir ${CMAKE_INSTALL_DATAROOTDIR}/doc/mini-daw)
set(pkg_dir ${CMAKE_BINARY_DIR}/linux-package)
file(MAKE_DIRECTORY ${pkg_dir})

install(TARGETS minidaw RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT ${pkg})
install(FILES ${PROJECT_SOURCE_DIR}/res/linux/mini-daw.desktop
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications COMPONENT ${pkg})
install(FILES ${PROJECT_SOURCE_DIR}/res/mini-daw-256.png
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/256x256/apps
        RENAME mini-daw.png COMPONENT ${pkg})
install(FILES ${PROJECT_SOURCE_DIR}/README.md ${PROJECT_SOURCE_DIR}/THIRD_PARTY.md
        DESTINATION ${doc_dir} COMPONENT ${pkg})

# The Debian copyright file: mini-daw's licence and where the bundled
# libraries' licences are listed.
file(READ ${PROJECT_SOURCE_DIR}/LICENSE minidaw_license)
file(WRITE ${pkg_dir}/copyright
"mini-daw\n"
"Source: https://github.com/maarten-boot/mini-daw\n\n"
"${minidaw_license}\n"
"mini-daw contains code of other projects, built into the program; their\n"
"licences (MIT, BSD, zlib, Boost) are listed in\n"
"/usr/share/doc/mini-daw/THIRD_PARTY.md.\n")
install(FILES ${pkg_dir}/copyright DESTINATION ${doc_dir} COMPONENT ${pkg})

# Compressed documents, as Debian wants them: the man page, CHANGELOG.md and
# a Debian changelog that points to it. gzip -n: no name or time stamp inside.
string(TIMESTAMP MINIDAW_MAN_DATE "%Y-%m-%d" UTC)
string(TIMESTAMP minidaw_deb_date "%a, %d %b %Y %H:%M:%S +0000" UTC)
set(MINIDAW_DEB_MAINTAINER "Maarten Boot <11140490+maarten-boot@users.noreply.github.com>")
configure_file(${PROJECT_SOURCE_DIR}/res/linux/mini-daw.1.in ${pkg_dir}/mini-daw.1 @ONLY)
file(WRITE ${pkg_dir}/changelog
"mini-daw (${PROJECT_VERSION}) unstable; urgency=medium\n\n"
"  * Release ${PROJECT_VERSION}; see /usr/share/doc/mini-daw/CHANGELOG.md.gz.\n\n"
" -- ${MINIDAW_DEB_MAINTAINER}  ${minidaw_deb_date}\n")
configure_file(${PROJECT_SOURCE_DIR}/CHANGELOG.md ${pkg_dir}/CHANGELOG.md COPYONLY)

find_program(MINIDAW_GZIP gzip REQUIRED)
set(gz_files)
foreach(f mini-daw.1 changelog CHANGELOG.md)
    add_custom_command(OUTPUT ${pkg_dir}/${f}.gz
        COMMAND ${MINIDAW_GZIP} -n -9 -c ${pkg_dir}/${f} > ${pkg_dir}/${f}.gz
        DEPENDS ${pkg_dir}/${f}
        VERBATIM)
    list(APPEND gz_files ${pkg_dir}/${f}.gz)
endforeach()
add_custom_target(minidaw_linux_docs ALL DEPENDS ${gz_files})
install(FILES ${pkg_dir}/mini-daw.1.gz DESTINATION ${CMAKE_INSTALL_MANDIR}/man1 COMPONENT ${pkg})
install(FILES ${pkg_dir}/changelog.gz ${pkg_dir}/CHANGELOG.md.gz DESTINATION ${doc_dir} COMPONENT ${pkg})

# --- CPack: the .deb ----------------------------------------------------------
set(CPACK_GENERATOR DEB)
set(CPACK_INSTALL_CMAKE_PROJECTS "${CMAKE_BINARY_DIR};mini-daw;${pkg};/")
set(CPACK_PACKAGE_NAME mini-daw)
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_STRIP_FILES ON)
set(CPACK_PACKAGE_CONTACT "${MINIDAW_DEB_MAINTAINER}")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "${MINIDAW_DEB_MAINTAINER}")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)           # mini-daw_<version>_amd64.deb
set(CPACK_DEBIAN_PACKAGE_SECTION sound)
set(CPACK_DEBIAN_PACKAGE_PRIORITY optional)
set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "https://github.com/maarten-boot/mini-daw")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "small MIDI and audio recorder with VST3 instrument hosting")
# The first line of the control file's Description is the summary; CPack
# adds this text below it as the long description.
set(CPACK_PACKAGE_DESCRIPTION
"mini-daw records MIDI and audio input on several tracks at once, with
monitoring and playback, and plays MIDI tracks through VST3 instruments.
It shows every input as a socket with a cable to its track, for beginners.
Projects can be exported as DAWproject files and as Ogg Vorbis, Opus,
FLAC or WAV audio; recordings can be compacted to FLAC.")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)            # Depends from the libraries the program uses
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "xdg-utils")  # opens folders and files (xdg-open)
set(CPACK_DEBIAN_PACKAGE_CONTROL_STRICT_PERMISSION ON)
include(CPack)
