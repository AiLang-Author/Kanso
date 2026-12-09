# people2vcard and vcard2people are two programs. VCardParser.cpp belongs
# to vcard2people.
renku_port_program(People2Vcard
    OUTPUT_NAME people2vcard
    EXCLUDE VCardParser.cpp vcard2people.cpp
)
renku_port_program(Vcard2People
    OUTPUT_NAME vcard2people
    EXCLUDE people2vcard.cpp
)
