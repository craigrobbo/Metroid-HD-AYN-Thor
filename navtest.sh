set -eu
mkdir -p tests
java -jar ecj.jar -proc:none -17 -d tests app/Nav.java app/NavTest.java app/Bindings.java app/BindingsTest.java
java -ea -cp tests uk.thor.atlas.NavTest
java -ea -cp tests uk.thor.atlas.BindingsTest
